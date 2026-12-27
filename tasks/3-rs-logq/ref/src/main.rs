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

fn valid_since(s: &str) -> bool {
    let shape = "dddd-dd-ddTdd:dd:dd";
    matches!(s.len(), 10 | 16 | 19)
        && s.bytes().zip(shape.bytes()).all(|(c, p)| if p == b'd' { c.is_ascii_digit() } else { c == p })
}

fn json(s: &str) -> String {
    let mut out = String::from("\"");
    for c in s.chars() {
        match c {
            '"' => out.push_str("\\\""),
            '\\' => out.push_str("\\\\"),
            c if (c as u32) < 0x20 => out.push_str(&format!("\\u{:04x}", c as u32)),
            c => out.push(c),
        }
    }
    out.push('"');
    out
}

fn main() {
    let mut as_json = false;
    let mut since: Option<String> = None;
    let mut level: Option<String> = None;
    let mut args = std::env::args().skip(1);
    while let Some(arg) = args.next() {
        match arg.as_str() {
            "--level" => level = Some(args.next().unwrap_or_else(|| fail("--level needs a value"))),
            "--json" => as_json = true,
            "--since" => {
                let value = args.next().unwrap_or_else(|| fail("--since needs a value"));
                if !valid_since(&value) {
                    fail("--since needs YYYY-MM-DD, YYYY-MM-DDTHH:MM or YYYY-MM-DDTHH:MM:SS");
                }
                since = Some(value);
            }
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
        if since.as_ref().is_some_and(|s| entry.time < s.as_str()) {
            continue;
        }
        if as_json {
            writeln!(out, "{{\"time\":{},\"level\":{},\"message\":{}}}", json(entry.time), json(entry.level), json(entry.message))
                .expect("write error");
            continue;
        }
        writeln!(out, "{} {} {}", entry.time, entry.level, entry.message).expect("write error");
    }
}
