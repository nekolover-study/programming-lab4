use std::sync::atomic::{AtomicBool, AtomicU32, AtomicUsize, Ordering::*};
use std::sync::{Barrier, Condvar, Mutex};
use std::thread;
use std::time::Instant;

const MODES: [&str; 6] = [
    "Mutex",
    "Semaphore",
    "Barrier",
    "SpinLock",
    "SpinWait",
    "Monitor",
];

fn symbol(x: &mut u32) -> u8 {
    *x ^= *x << 13;
    *x ^= *x >> 17;
    *x ^= *x << 5;
    (33 + *x % 94) as u8
}

// Двоичный семафор: поток забирает разрешение до записи и возвращает после неё.
struct Permit {
    free: Mutex<bool>,
    ready: Condvar,
}
impl Permit {
    fn with(&self, write: impl FnOnce()) {
        let mut free = self
            .ready
            .wait_while(self.free.lock().unwrap(), |v| !*v)
            .unwrap();
        *free = false;
        drop(free);
        write();
        *self.free.lock().unwrap() = true;
        self.ready.notify_one();
    }
}

#[derive(Default)]
struct Monitor {
    tickets: Mutex<(usize, usize)>,
    changed: Condvar,
}
impl Monitor {
    fn with(&self, write: impl FnOnce()) {
        let mut state = self.tickets.lock().unwrap();
        let number = state.0;
        state.0 += 1;
        drop(self.changed.wait_while(state, |s| s.1 != number).unwrap());
        write();
        self.tickets.lock().unwrap().1 += 1;
        self.changed.notify_all();
    }
}

fn race(n: usize, k: usize, mode: &str, show: bool) -> Result<(), String> {
    let gate = Mutex::new(());
    let permit = Permit {
        free: Mutex::new(true),
        ready: Condvar::new(),
    };
    let monitor = Monitor::default();
    let phase = Barrier::new(n);
    let busy = AtomicBool::new(false);
    let used = AtomicUsize::new(0);
    let finish = AtomicUsize::new(0);
    let buffer: Vec<_> = (0..n * k).map(|_| AtomicU32::new(0)).collect();
    let start = (Mutex::new(None), Condvar::new());
    let mut order = vec![0; n];
    let begin = Instant::now();
    thread::scope(|scope| -> Result<(), String> {
        let mut workers = Vec::new();
        for id in 0..n {
            let work = |id: usize| {
                let ready = start
                    .1
                    .wait_while(start.0.lock().unwrap(), |s| s.is_none())
                    .unwrap();
                if *ready != Some(true) {
                    return 0;
                }
                drop(ready);
                let mut state = 100 + id as u32;
                for step in 0..k {
                    let item = (id as u32) << 8 | symbol(&mut state) as u32;
                    // Вся пара чтение-запись позиции защищена выбранным примитивом.
                    let append = || {
                        let i = used.load(Relaxed);
                        buffer[i].store(item, Relaxed);
                        used.store(i + 1, Relaxed);
                    };
                    match mode {
                        "Mutex" => {
                            let _lock = gate.lock().unwrap();
                            append();
                        }
                        "Semaphore" => permit.with(append),
                        "Barrier" => {
                            buffer[step * n + id].store(item, Relaxed);
                            phase.wait();
                        }
                        "SpinLock" | "SpinWait" => {
                            let mut delay = 1;
                            while busy.swap(true, Acquire) {
                                if mode == "SpinWait" && delay < 64 {
                                    for _ in 0..delay {
                                        std::hint::spin_loop();
                                    }
                                    delay *= 2;
                                } else {
                                    thread::yield_now();
                                }
                            }
                            append();
                            busy.store(false, Release);
                        }
                        "Monitor" => monitor.with(append),
                        _ => unreachable!(),
                    }
                }
                finish.fetch_add(1, Relaxed)
            };
            match thread::Builder::new().spawn_scoped(scope, move || work(id)) {
                Ok(worker) => workers.push(worker),
                Err(err) => {
                    *start.0.lock().unwrap() = Some(false);
                    start.1.notify_all();
                    return Err(err.to_string());
                }
            }
        }
        *start.0.lock().unwrap() = Some(true);
        start.1.notify_all();
        for (id, worker) in workers.into_iter().enumerate() {
            order[worker.join().unwrap()] = id;
        }
        Ok(())
    })?;
    let elapsed = begin.elapsed();
    let mut tracks = vec![String::new(); n];
    for slot in &buffer {
        let item = slot.load(Relaxed);
        let id = (item >> 8) as usize;
        let c = item as u8;
        if id >= n || !(33..=126).contains(&c) {
            return Err("invalid ASCII or owner".into());
        }
        tracks[id].push(c as char);
    }
    for (id, track) in tracks.iter().enumerate() {
        let mut state = 100 + id as u32;
        if track.len() != k || track.bytes().any(|c| c != symbol(&mut state)) {
            return Err("wrong sequence".into());
        }
    }
    println!(
        "{mode} {n}x{k} = {} ASCII OK  {} us",
        n * k,
        elapsed.as_micros()
    );
    if show {
        for (pos, id) in order.iter().enumerate() {
            println!("{}. #{} {}", pos + 1, id + 1, &tracks[*id][..k.min(40)]);
        }
    }
    Ok(())
}

fn main() -> Result<(), String> {
    let a: Vec<_> = std::env::args().skip(1).collect();
    if !(2..=4).contains(&a.len()) || (a.len() == 4 && a[3] != "--show") {
        return Err("race_rust players steps [mode|all] [--show]".into());
    }
    let n = a[0].parse().unwrap_or(0);
    let k = a[1].parse().unwrap_or(0);
    if !(1..=64).contains(&n) || !(1..=100000).contains(&k) {
        return Err("invalid size".into());
    }
    let choice = a.get(2).map(String::as_str).unwrap_or("all");
    if choice != "all" && !MODES.contains(&choice) {
        return Err("unknown mode".into());
    }
    for mode in MODES {
        if choice == "all" || choice == mode {
            race(n, k, mode, a.len() == 4)?;
        }
    }
    Ok(())
}
