use std::ffi::{c_char, c_int, CStr};
use std::mem::ManuallyDrop;
use std::ptr;
use std::slice;

#[repr(C)]
pub struct TqdBuffer {
    pub data: *mut u8,
    pub size: usize,
}

impl Default for TqdBuffer {
    fn default() -> Self {
        Self {
            data: ptr::null_mut(),
            size: 0,
        }
    }
}

pub enum TqdContext {}

pub const TQD_OK: c_int = 0;

unsafe extern "C" {
    pub fn tqd_abi_version() -> u32;
    pub fn tqd_ctx_create() -> *mut TqdContext;
    pub fn tqd_ctx_destroy(ctx: *mut TqdContext);
    pub fn tqd_last_error(ctx: *const TqdContext) -> *const c_char;
    pub fn tqd_buffer_free(buf: *mut TqdBuffer);

    pub fn tqd_validate_tqd_buffer(
        ctx: *mut TqdContext,
        data: *const u8,
        size: usize,
    ) -> c_int;

    pub fn tqd_convert_tqd_buffer_to_json_buffer(
        ctx: *mut TqdContext,
        data: *const u8,
        size: usize,
        indent: c_int,
        out: *mut TqdBuffer,
    ) -> c_int;

    pub fn tqd_convert_tqd_buffer_to_tqb_buffer(
        ctx: *mut TqdContext,
        data: *const u8,
        size: usize,
        out: *mut TqdBuffer,
    ) -> c_int;

    pub fn tqd_convert_tqb_buffer_to_tqd_buffer(
        ctx: *mut TqdContext,
        data: *const u8,
        size: usize,
        indent: c_int,
        out: *mut TqdBuffer,
    ) -> c_int;

    pub fn tqd_convert_json_buffer_to_tqd_buffer(
        ctx: *mut TqdContext,
        data: *const u8,
        size: usize,
        indent: c_int,
        out: *mut TqdBuffer,
    ) -> c_int;
}

#[derive(Debug, Clone, PartialEq, Eq)]
pub struct TqdError {
    pub code: c_int,
    pub message: String,
}

impl std::fmt::Display for TqdError {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        if self.message.is_empty() {
            write!(f, "TQDF FFI error (code={})", self.code)
        } else {
            write!(f, "TQDF FFI error (code={}): {}", self.code, self.message)
        }
    }
}

impl std::error::Error for TqdError {}

/// C ABI tarafından ayrılan `TqdBuffer` sahipliğini tutan RAII sarmalayıcı.
/// Scope dışına çıkıldığında `tqd_buffer_free` otomatik çağrılır.
pub struct OwnedBuffer {
    raw: ManuallyDrop<TqdBuffer>,
}

impl OwnedBuffer {
    /// # Safety
    /// `raw`, `tqd_buffer_free` ile serbest bırakılabilir geçerli bir `TqdBuffer`
    /// sözleşmesine uymalı ve başka bir sahiplik mekanizmasına verilmemiş olmalıdır.
    pub unsafe fn from_raw(raw: TqdBuffer) -> Self {
        Self {
            raw: ManuallyDrop::new(raw),
        }
    }

    pub fn as_slice(&self) -> &[u8] {
        if self.raw.data.is_null() || self.raw.size == 0 {
            &[]
        } else {
            unsafe { slice::from_raw_parts(self.raw.data, self.raw.size) }
        }
    }

    pub fn len(&self) -> usize {
        self.raw.size
    }

    pub fn is_empty(&self) -> bool {
        self.raw.size == 0 || self.raw.data.is_null()
    }

    /// İçeriği Rust `Vec<u8>` olarak kopyalar ve C tamponunu hemen serbest bırakır.
    pub fn into_vec(self) -> Vec<u8> {
        let this = ManuallyDrop::new(self);
        let out = this.as_slice().to_vec();

        // SAFETY: `this` is wrapped in `ManuallyDrop`, so `Drop` will not run.
        // Reading `raw` via `ptr::read` moves the inner `ManuallyDrop<TqdBuffer>`
        // out once so we can release the C buffer without double-free.
        let mut raw = unsafe { ptr::read(&raw const this.raw) };
        if !raw.data.is_null() || raw.size != 0 {
            unsafe {
                tqd_buffer_free(&mut *raw);
            }
            raw.data = ptr::null_mut();
            raw.size = 0;
        }
        out
    }

    fn free_now(&mut self) {
        if !self.raw.data.is_null() || self.raw.size != 0 {
            unsafe {
                tqd_buffer_free(&mut *self.raw);
            }
            self.raw.data = ptr::null_mut();
            self.raw.size = 0;
        }
    }
}

impl AsRef<[u8]> for OwnedBuffer {
    fn as_ref(&self) -> &[u8] {
        self.as_slice()
    }
}

impl Drop for OwnedBuffer {
    fn drop(&mut self) {
        self.free_now();
    }
}

impl std::fmt::Debug for OwnedBuffer {
    fn fmt(&self, f: &mut std::fmt::Formatter<'_>) -> std::fmt::Result {
        f.debug_struct("OwnedBuffer")
            .field("len", &self.raw.size)
            .field("is_null", &self.raw.data.is_null())
            .finish()
    }
}

unsafe impl Send for OwnedBuffer {}
unsafe impl Sync for OwnedBuffer {}

pub struct Context {
    ptr: *mut TqdContext,
}

impl Context {
    pub fn new() -> Result<Self, TqdError> {
        let ptr = unsafe { tqd_ctx_create() };
        if ptr.is_null() {
            return Err(TqdError {
                code: -1,
                message: "tqd_ctx_create returned null".to_string(),
            });
        }
        Ok(Self { ptr })
    }

    fn last_error_message(&self) -> String {
        let err_ptr = unsafe { tqd_last_error(self.ptr) };
        if err_ptr.is_null() {
            return String::new();
        }
        unsafe { CStr::from_ptr(err_ptr) }
            .to_string_lossy()
            .into_owned()
    }

    fn check_status(&self, code: c_int) -> Result<(), TqdError> {
        if code == TQD_OK {
            Ok(())
        } else {
            Err(TqdError {
                code,
                message: self.last_error_message(),
            })
        }
    }

    pub fn validate_tqd(&self, input: &[u8]) -> Result<(), TqdError> {
        let (ptr, len) = slice_parts(input);
        let code = unsafe { tqd_validate_tqd_buffer(self.ptr, ptr, len) };
        self.check_status(code)
    }

    pub fn tqd_to_json(&self, input: &[u8], indent: c_int) -> Result<OwnedBuffer, TqdError> {
        let (ptr, len) = slice_parts(input);
        let mut out = TqdBuffer::default();
        let code = unsafe {
            tqd_convert_tqd_buffer_to_json_buffer(self.ptr, ptr, len, indent, &mut out)
        };
        if code != TQD_OK {
            unsafe { tqd_buffer_free(&mut out) };
            return Err(TqdError {
                code,
                message: self.last_error_message(),
            });
        }
        Ok(unsafe { OwnedBuffer::from_raw(out) })
    }

    pub fn tqd_to_tqb(&self, input: &[u8]) -> Result<OwnedBuffer, TqdError> {
        let (ptr, len) = slice_parts(input);
        let mut out = TqdBuffer::default();
        let code =
            unsafe { tqd_convert_tqd_buffer_to_tqb_buffer(self.ptr, ptr, len, &mut out) };
        if code != TQD_OK {
            unsafe { tqd_buffer_free(&mut out) };
            return Err(TqdError {
                code,
                message: self.last_error_message(),
            });
        }
        Ok(unsafe { OwnedBuffer::from_raw(out) })
    }

    pub fn tqb_to_tqd(&self, input: &[u8], indent: c_int) -> Result<OwnedBuffer, TqdError> {
        let (ptr, len) = slice_parts(input);
        let mut out = TqdBuffer::default();
        let code = unsafe {
            tqd_convert_tqb_buffer_to_tqd_buffer(self.ptr, ptr, len, indent, &mut out)
        };
        if code != TQD_OK {
            unsafe { tqd_buffer_free(&mut out) };
            return Err(TqdError {
                code,
                message: self.last_error_message(),
            });
        }
        Ok(unsafe { OwnedBuffer::from_raw(out) })
    }

    pub fn json_to_tqd(&self, input: &[u8], indent: c_int) -> Result<OwnedBuffer, TqdError> {
        let (ptr, len) = slice_parts(input);
        let mut out = TqdBuffer::default();
        let code = unsafe {
            tqd_convert_json_buffer_to_tqd_buffer(self.ptr, ptr, len, indent, &mut out)
        };
        if code != TQD_OK {
            unsafe { tqd_buffer_free(&mut out) };
            return Err(TqdError {
                code,
                message: self.last_error_message(),
            });
        }
        Ok(unsafe { OwnedBuffer::from_raw(out) })
    }
}

impl Drop for Context {
    fn drop(&mut self) {
        if !self.ptr.is_null() {
            unsafe { tqd_ctx_destroy(self.ptr) };
            self.ptr = ptr::null_mut();
        }
    }
}

fn slice_parts(slice: &[u8]) -> (*const u8, usize) {
    if slice.is_empty() {
        (ptr::null(), 0)
    } else {
        (slice.as_ptr(), slice.len())
    }
}