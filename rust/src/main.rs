use std::{
    io::{self, Read},
    thread,
    time::Instant,
};
struct Service<'a> {
    _name: &'a str,
    _card: &'a str,
    date: &'a str,
    op: &'a str,
    amount: u64,
}
fn cards(input: &str) {
    let mut lines = input.lines();
    let mut header = lines.next().unwrap().split_whitespace();
    let n: usize = header.next().unwrap().parse().unwrap();
    let k: usize = header.next().unwrap().parse().unwrap();
    let op = header.next().unwrap();
    let from = header.next().unwrap();
    let to = header.next().unwrap();
    assert!(from <= to && (1..=256).contains(&k));
    let rows: Vec<_> = lines
        .map(|s| {
            let a: Vec<_> = s.split('|').collect();
            let amount = a[4].parse().unwrap();
            assert!(amount <= 1_000_000_000_000);
            Service {
                _name: a[0],
                _card: a[1],
                date: a[2],
                op: a[3],
                amount,
            }
        })
        .collect();
    assert_eq!(rows.len(), n);
    let sum = |l: usize, r: usize| {
        rows[l..r]
            .iter()
            .filter(|x| x.op == op && from <= x.date && x.date <= to)
            .map(|x| x.amount)
            .sum::<u64>()
    };
    let t = Instant::now();
    let seq = sum(0, n);
    let elapsed = t.elapsed();
    let t = Instant::now();
    let par = thread::scope(|scope| {
        let jobs: Vec<_> = (0..k)
            .map(|i| scope.spawn(move || sum(n * i / k, n * (i + 1) / k)))
            .collect();
        jobs.into_iter().map(|j| j.join().unwrap()).sum::<u64>()
    });
    let parallel = t.elapsed();
    assert_eq!(seq, par);
    println!(
        "sequential {seq} kopecks {} ns\nparallel {par} kopecks {} ns",
        elapsed.as_nanos(),
        parallel.as_nanos()
    );
}
fn fits(a: &[u64], b: &[u64]) -> bool {
    a.iter().zip(b).all(|(x, y)| x <= y)
}
fn banker(input: &str) {
    let mut it = input.split_whitespace().map(|s| s.parse::<u64>().unwrap());
    let n = it.next().unwrap() as usize;
    let m = it.next().unwrap() as usize;
    assert!((1..=10000).contains(&n) && (1..=1000).contains(&m));
    let mut read = || {
        let row: Vec<_> = it.by_ref().take(m).collect();
        assert_eq!(row.len(), m);
        assert!(row.iter().all(|&x| x <= 1_000_000_000));
        row
    };
    let mut free = read();
    let mut allocated: Vec<_> = (0..n).map(|_| read()).collect();
    let mut need: Vec<_> = (0..n).map(|_| read()).collect();
    for i in 0..n {
        assert!(fits(&allocated[i], &need[i]));
        for j in 0..m {
            need[i][j] -= allocated[i][j]
        }
    }
    let p = it.next().unwrap() as usize;
    let request: Vec<_> = it.collect();
    assert_eq!(request.len(), m);
    if !fits(&request, &need[p]) {
        println!("EXCEEDS NEED");
        return;
    }
    if !fits(&request, &free) {
        println!("WAIT");
        return;
    }
    for j in 0..m {
        free[j] -= request[j];
        allocated[p][j] += request[j];
        need[p][j] -= request[j];
    }
    let mut order = vec![];
    let mut done = vec![false; n];
    while order.len() < n {
        let before = order.len();
        for i in 0..n {
            if !done[i] && fits(&need[i], &free) {
                for (x, y) in free.iter_mut().zip(&allocated[i]) {
                    *x += y
                }
                done[i] = true;
                order.push(format!("P{i}"));
            }
        }
        if before == order.len() {
            println!("UNSAFE");
            return;
        }
    }
    println!("SAFE {}", order.join(" "));
}
fn main() {
    let mut input = String::new();
    io::stdin().read_to_string(&mut input).unwrap();
    match std::env::args().nth(1).as_deref() {
        Some("cards") => cards(&input),
        Some("banker") => banker(&input),
        _ => eprintln!("cards | banker"),
    }
}
