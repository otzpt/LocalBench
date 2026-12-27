use std::io::{self, BufRead, Write};
use std::process::exit;

struct Line<'a> {
    time: &'a str,
    level: &'a str,
    message: &'a str,
}

fn parse(line: &str) -> Option<Line<'_>> {
    let mut parts = line.splitn(3, ' ');
    Some(Line { time: parts.next()?, level: parts.next()?, message: parts.next()? })
}

fn fail(msg: &str) -> ! {
    eprintln!("logq: {msg}");
    exit(2);
}

fn main() {
    let mut level: Option<String> = None;
    let mut args = std::env::args().skip(1);
    while let Some(arg) = args.next() {
        match arg.as_str() {
            "--level" => level = Some(args.next().unwrap_or_else(|| fail("--level needs a value"))),
            other => fail(&format!("unknown option {other}")),
        }
    }

    let stdin = io::stdin();
    let mut out = io::stdout().lock();
    for line in stdin.lock().lines() {
        let line = line.expect("read error");
        let Some(entry) = parse(&line) else { continue };
        if level.as_ref().is_some_and(|l| !l.eq_ignore_ascii_case(entry.level)) {
            continue;
        }
        writeln!(out, "{} {} {}", entry.time, entry.level, entry.message).expect("write error");
    }
}
