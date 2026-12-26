// MAGPIEdx's own board_image.rs and appearance.rs, unchanged, round a little program. See main() for the arguments.
#![allow(dead_code)]
#[path = "/Users/john/sources/dec17-mdx/MAGPIE-points/gui/src/appearance.rs"]
pub mod appearance;
pub mod state {
    use serde::{Deserialize, Serialize};
    use std::collections::BTreeMap;
    use crate::appearance::*;
    #[derive(Clone, Copy, Debug, Default, PartialEq, Eq, Serialize, Deserialize)]
    #[serde(rename_all = "lowercase")]
    pub enum TileOwner { #[default] None, Strip, Top, Corner, Tint, Ring }
    pub struct Settings { pub premium_labels: bool, pub premium_style: PremiumStyle, pub letter_rows: bool, pub tile_style: TileStyle, pub tile_text_size: u32, pub blank_lowercase: bool, pub blank_mark: BlankMark, pub blank_mark_width: u32, pub tile_owner: TileOwner, pub colors: BTreeMap<String, String> }
}
pub mod platform {
    #[derive(Clone, Debug, PartialEq)]
    pub struct BoardPicture { pub position: magpie_client::types::Position, pub last: Vec<(usize, usize)>, pub distribution: Option<magpie_client::types::Distribution>, pub look: crate::appearance::BoardLook }
    #[path = "/Users/john/sources/dec17-mdx/MAGPIE-points/gui/src/platform/board_image.rs"]
    pub mod board_image;
    pub fn save_png(s: &str, w: u32, h: u32, p: &std::path::Path) { board_image::save_svg(s, w, h, p).unwrap(); }
}
use magpie_client::types::*;
/// oracle OUT.svg SIZE light|dark CGP LOOK r,c r,c ... (the last play's squares; LOOK: words out of raised upper plain and a blank mark's own, joined by commas); or: oracle png IN.svg W H OUT.png; or: oracle ttf IN.woff2 OUT.ttf
fn main() {
    let a: Vec<String> = std::env::args().collect();
    if a[1] == "ttf" { let w = std::fs::read(&a[2]).unwrap(); std::fs::write(&a[3], woff2_patched::decode::convert_woff2_to_ttf(&mut &w[..]).unwrap()).unwrap(); return; }
    if a[1] == "png" { let s = std::fs::read_to_string(&a[2]).unwrap(); platform::save_png(&s, a[3].parse().unwrap(), a[4].parse().unwrap(), std::path::Path::new(&a[5])); return; }
    let pts = [1, 3, 3, 2, 1, 4, 2, 4, 1, 8, 5, 1, 3, 1, 1, 3, 10, 1, 1, 1, 1, 4, 4, 8, 4, 10];
    let letters = (0..26).map(|i| { let l = ((b'A' + i) as char).to_string(); DistributionLetter { blank: l.to_lowercase(), letter: l, count: 1, score: pts[i as usize], vowel: false } }).collect();
    let has = |w: &str| a[5].split(',').any(|x| x == w);
    let p = platform::BoardPicture { position: Position::from_cgp(&a[4], 0, None).unwrap(), last: a[6..].iter().map(|s| { let (r, c) = s.split_once(',').unwrap(); (r.parse().unwrap(), c.parse().unwrap()) }).collect(),
        distribution: Some(Distribution { name: "english".into(), letters }), look: appearance::BoardLook { light: a[3] == "light", tile_style: if has("raised") { appearance::TileStyle::Raised } else { appearance::TileStyle::Flat }, blank_lowercase: !has("upper"),
            premium_style: if has("plain") { appearance::PremiumStyle::Plain } else { appearance::PremiumStyle::Filled }, blank_mark: appearance::BlankMark::ALL.into_iter().find(|m| has(m.attribute())).unwrap_or_default(), ..Default::default() } };
    std::fs::write(&a[1], platform::board_image::board_svg(&p, a[2].parse().unwrap())).unwrap();
}
