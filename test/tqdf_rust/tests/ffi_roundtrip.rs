use tqdf_rust::tqdf_ffi::{Context, TQD_OK};

const SAMPLE_TQD: &[u8] =
    b"[meta]\nstring name : \"tqdf\"\nint version : 2\nbool enabled : true\n[end]\n";

#[test]
fn tqd_json_and_tqb_roundtrip() {
    let ctx = Context::new().expect("context creation failed");
    ctx.validate_tqd(SAMPLE_TQD).expect("valid TQD expected");

    let json_buf = ctx.tqd_to_json(SAMPLE_TQD, 2).expect("TQD -> JSON failed");
    let json_bytes = json_buf.into_vec();
    let json_text = std::str::from_utf8(&json_bytes).expect("JSON must be UTF-8");
    assert!(json_text.contains("meta"));

    let tqd_buf = ctx
        .json_to_tqd(json_text.as_bytes(), 1)
        .expect("JSON -> TQD failed");
    ctx.validate_tqd(tqd_buf.as_slice()).expect("TQD invalid");
    drop(tqd_buf);

    let tqb_buf = ctx.tqd_to_tqb(SAMPLE_TQD).expect("TQD -> TQB failed");
    let roundtrip = ctx
        .tqb_to_tqd(tqb_buf.as_slice(), 1)
        .expect("TQB -> TQD failed");
    assert!(std::str::from_utf8(roundtrip.as_slice())
        .unwrap()
        .contains("[meta]"));

    drop(roundtrip);
    drop(tqb_buf);
}

#[test]
fn invalid_tqd_sets_error() {
    let ctx = Context::new().expect("context creation failed");
    let err = match ctx.tqd_to_json(b"[broken\nint x :\n", 2) {
        Ok(_) => panic!("invalid TQD must fail"),
        Err(e) => e,
    };
    assert_ne!(err.code, TQD_OK);
    assert!(!err.message.is_empty());
}
