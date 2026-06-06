/*
 * Copyright (C) 2026 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

use statslog_rust::{ble_scan_state_changed, test_atom_reported};
use statslog_rust_header::Atoms;

#[test]
fn atom_id_constants_test() {
    assert_eq!(Atoms::BleScanStateChanged as i32, 2);
    assert_eq!(Atoms::ProcessStateChanged as i32, 3);
    assert_eq!(Atoms::BootSequenceReported as i32, 57);
}

#[test]
fn atom_enum_test() {
    assert_eq!(ble_scan_state_changed::State::Off as i32, 0);
    assert_eq!(ble_scan_state_changed::State::On as i32, 1);
    assert_eq!(ble_scan_state_changed::State::Reset as i32, 2);
}

#[test]
fn test_atom_reported_api_test() {
    assert_eq!(Atoms::TestAtomReported as i32, 205);

    assert_eq!(test_atom_reported::State::Unknown as i32, 0);
    assert_eq!(test_atom_reported::State::Off as i32, 1);
    assert_eq!(test_atom_reported::State::On as i32, 2);

    assert_eq!(test_atom_reported::RepeatedEnumField::Unknown as i32, 0);
    assert_eq!(test_atom_reported::RepeatedEnumField::Off as i32, 1);
    assert_eq!(test_atom_reported::RepeatedEnumField::On as i32, 2);

    // 2. Define the expected function signature.
    // This mirrors the CPP typedef. We use the specific types the generator
    // is expected to produce (slices for repeated fields).
    type WriteApi = fn(
        &[i32],                                   // attribution uids
        &[&str],                                  // attribution tags
        i32,                                      // int_field
        i64,                                      // long_field
        f32,                                      // float_field
        &str,                                     // string_field
        bool,                                     // boolean_field
        test_atom_reported::State,                // enum state
        &[u8],                                    // bytes_field
        &[i32],                                   // repeated_int_field
        &[i64],                                   // repeated_long_field
        &[f32],                                   // repeated_float_field
        &[&str],                                  // repeated_string_field
        &[bool],                                  // repeated_bool_field
        &[test_atom_reported::RepeatedEnumField], // repeated_enum_field
    ) -> statslog_rust_header::StatsResult;

    // 3. Compile-time Assignment check.
    // This will fail to compile if the generated stats_write signature deviates.
    let atom_write_api: WriteApi = test_atom_reported::stats_write;

    // 4. Runtime pointer check (optional but provides parity with the CPP test)
    let ptr = atom_write_api as *const ();
    assert!(!ptr.is_null(), "The generated stats_write function pointer is null");
}
