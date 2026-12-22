#[path = "task3/banker.rs"]
mod banker;
#[path = "task2/cards.rs"]
mod cards;
use std::io::{self, Read};

fn main() {
    let mut input = String::new();
    io::stdin().read_to_string(&mut input).unwrap();
    match std::env::args().nth(1).as_deref() {
        Some("cards") => cards::cards(&input),
        Some("banker") => banker::banker(&input),
        _ => eprintln!("cards | banker"),
    }
}
