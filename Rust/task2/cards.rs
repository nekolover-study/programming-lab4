use std::{thread, time::Instant};

struct Service<'a> {
    _name: &'a str,
    _card: &'a str,
    date: &'a str,
    op: &'a str,
    amount: u64,
}
pub fn cards(input: &str) {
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
