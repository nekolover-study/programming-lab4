fn fits(a: &[u64], b: &[u64]) -> bool {
    a.iter().zip(b).all(|(x, y)| x <= y)
}
pub fn banker(input: &str) {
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
