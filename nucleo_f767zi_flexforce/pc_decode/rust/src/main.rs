use std::io::Read;
use std::net::UdpSocket;
use std::time::{Duration, Instant};

/* ================= Protocol ================= */

const HEADER: u16 = 0xA5A5;
const MAX_CHANNELS: usize = 16;

/* ================= Main ================= */

fn main() {
    /* ---------- Open serial ---------- */
    let port_name = "/dev/ttyACM1";
    let baud_rate = 115_200; // ignored for USB CDC

    let mut port = serialport::new(port_name, baud_rate)
        .timeout(Duration::from_millis(10))
        .open()
        .expect("Failed to open serial port");

    /* ---------- Open UDP ---------- */
    let socket = UdpSocket::bind("127.0.0.1:0")
        .expect("Failed to bind UDP socket");

    let udp_target = "127.0.0.1:9000";

    /* ---------- Buffers ---------- */
    let mut rx: Vec<u8> = Vec::with_capacity(4096);
    let mut buf = [0u8; 128];

    let mut adc = [0u16; MAX_CHANNELS];

    let mut frame_count = 0u32;
    let mut dropped_frames = 0u32;

    // let mut last_seq: Option<u16> = None;
    let mut sequence: u16 = 0;
    let mut last_seq:u16 = 0;
    let mut last_time = Instant::now();

    loop {
        /* ---------- Read USB ---------- */
        if let Ok(n) = port.read(&mut buf) {
            if n > 0 {
                rx.extend_from_slice(&buf[..n]);
            }
        }

        /* ---------- Parse frames ---------- */
        while rx.len() >= 6 {
            let hdr = u16::from_le_bytes([rx[0], rx[1]]);
            if hdr != HEADER {
                rx.remove(0); // resync
                continue;
            }

            sequence = u16::from_le_bytes([rx[2], rx[3]]);
            let n_channels = u16::from_le_bytes([rx[4], rx[5]]) as usize;

            if n_channels == 0 || n_channels > MAX_CHANNELS {
                rx.drain(0..2);
                continue;
            }

            let frame_size = 6 + n_channels * 2;
            if rx.len() < frame_size {
                break;
            }

            /* ---------- Sequence check ---------- */
            // if let Some(prev) = last_seq {
            //     let expected = prev.wrapping_add(1);
            //     if sequence != expected {
            //         let lost = sequence.wrapping_sub(expected);
            //         dropped_frames += lost as u32;
            //     }
            // }
            // last_seq = Some(sequence);
            if sequence != last_seq.wrapping_add(1) {
                let lost = sequence.wrapping_sub(last_seq.wrapping_add(1));
                dropped_frames += lost as u32;
                // println!("Dropped frames detected: {}, sequence: {}, last_seq: {}", lost, sequence, last_seq);
            }
            last_seq = sequence;

            /* ---------- Extract ADC ---------- */
            for i in 0..n_channels {
                let idx = 6 + i * 2;
                adc[i] = u16::from_le_bytes([rx[idx], rx[idx + 1]]);
            }

            rx.drain(0..frame_size);
            frame_count += 1;

            /* ---------- Send UDP ---------- */
            let mut payload = Vec::with_capacity(n_channels * 2);
            for i in 0..n_channels {
                payload.extend_from_slice(&adc[i].to_le_bytes());
            }
            let _ = socket.send_to(&payload, udp_target);
        }

        /* ---------- FPS monitor ---------- */
        if last_time.elapsed() >= Duration::from_millis(1000) {
            println!(
                "FPS: {}, Dropped: {}, Sequence: {}",
                frame_count, dropped_frames, sequence
            );

            println!(
                "ADC: {}",
                adc[..]
                    .iter()
                    .map(|v| v.to_string())
                    .collect::<Vec<_>>()
                    .join(", ")
            );

            frame_count = 0;
            dropped_frames = 0;
            last_time = Instant::now();
        }
    }
}



// use std::io::Read;
// use std::net::UdpSocket;
// use std::time::{Duration, Instant};

// /* ================= Protocol ================= */

// const HEADER: u16 = 0xA5A5;
// const N_CHANNELS: usize = 8;
// const FRAME_SIZE: usize = 2 + 2 * N_CHANNELS;

// /* ================= Main ================= */

// fn main() {
//     /* ---------- Open serial ---------- */
//     let port_name = "/dev/ttyACM1";
//     let baud_rate = 115_200; // ignored for USB CDC

//     let mut port = serialport::new(port_name, baud_rate)
//         .timeout(Duration::from_millis(10))
//         .open()
//         .expect("Failed to open serial port");

//     /* ---------- Open UDP ---------- */
//     let socket = UdpSocket::bind("127.0.0.1:0")
//         .expect("Failed to bind UDP socket");

//     let udp_target = "127.0.0.1:9000";

//     /* ---------- Buffers ---------- */
//     let mut rx: Vec<u8> = Vec::with_capacity(2048);
//     let mut buf = [0u8; 64];

//     let mut frame_count = 0u32;
//     let mut last_time = Instant::now();
//     let mut adc = [0u16; N_CHANNELS];

//     loop {
//         /* ---------- Read USB ---------- */
//         if let Ok(n) = port.read(&mut buf) {
//             if n > 0 {
//                 rx.extend_from_slice(&buf[..n]);
//             }
//         }

//         /* ---------- Parse frames ---------- */
//         while rx.len() >= 2 {
//             let hdr = u16::from_le_bytes([rx[0], rx[1]]);
//             if hdr != HEADER {
//                 rx.remove(0); // resync
//                 continue;
//             }

//             if rx.len() < FRAME_SIZE {
//                 break;
//             }

//             for i in 0..N_CHANNELS {
//                 let idx = 2 + i * 2;
//                 adc[i] = u16::from_le_bytes([rx[idx], rx[idx + 1]]);
//             }

//             rx.drain(0..FRAME_SIZE);
//             frame_count += 1;

//             /* ---------- Send UDP ---------- */
//             let mut payload = [0u8; 2 * N_CHANNELS];
//             for (i, v) in adc.iter().enumerate() {
//                 payload[i * 2..i * 2 + 2].copy_from_slice(&v.to_le_bytes());
//             }

//             let _ = socket.send_to(&payload, udp_target);
//         }

//         /* ---------- FPS monitor ---------- */
//         if last_time.elapsed() >= Duration::from_millis(1000) {
//             println!("Frames per second: {}", frame_count);
//             println!(
//                 "ADC values: {}",
//                 adc.iter()
//                     .map(|v| v.to_string())
//                     .collect::<Vec<String>>()
//                     .join(", ")
//             );
//             frame_count = 0;
//             last_time = Instant::now();
//         }
//     }
// }





// use std::io::Read;
// use std::time::{Duration, Instant};

// /* ================= Protocol ================= */

// const HEADER: u16 = 0xA5A5;
// const N_CHANNELS: usize = 8;
// const FRAME_SIZE: usize = 2 + 2 * N_CHANNELS;

// /* ================= Main ================= */

// fn main() {
//     let port_name = "/dev/ttyACM1";
//     let baud_rate = 115_200; // ignored by USB CDC

//     let mut port = serialport::new(port_name, baud_rate)
//         .timeout(Duration::from_millis(10))
//         .open()
//         .expect("Failed to open serial port");

//     let mut rx: Vec<u8> = Vec::with_capacity(2048);
//     let mut buf = [0u8; 64];

//     let mut msg_count: u32 = 0;
//     let mut last_time = Instant::now();
//     let mut adc = [0u16; N_CHANNELS];

//     loop {
//         match port.read(&mut buf) {
//             Ok(n) if n > 0 => rx.extend_from_slice(&buf[..n]),
//             _ => {}
//         }

//         /* -------- Frame parser -------- */
//         while rx.len() >= 2 {
//             let hdr = u16::from_le_bytes([rx[0], rx[1]]);

//             if hdr != HEADER {
//                 rx.remove(0); // resync stream
//                 continue;
//             }

//             if rx.len() < FRAME_SIZE {
//                 break;
//             }

//             // Decode ADC values
//             for i in 0..N_CHANNELS {
//                 let idx = 2 + i * 2;
//                 adc[i] = u16::from_le_bytes([rx[idx], rx[idx + 1]]);
//             }

//             rx.drain(0..FRAME_SIZE);
//             msg_count += 1;

//             // Debug example
//             // println!("ADC[0] = {}", adc[0]);
//         }

//         /* -------- 1 second counter -------- */
//         if last_time.elapsed() >= Duration::from_millis(1000) {
//             println!("Messages per second: {}", msg_count);
//             for i in 0..N_CHANNELS {
//                 print!("ADC[{}] = {}, ", i, adc[i]);
//             }
//             println!();
//             msg_count = 0;
//             last_time = Instant::now();
//         }
//     }
// }
