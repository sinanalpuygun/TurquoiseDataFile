#  python3 -m unittest test/src/test_tqd_buffer_ctypes.py -v
import ctypes
import json
import os
import platform
import unittest
from pathlib import Path


class TqdBuffer(ctypes.Structure):
    _fields_ = [
        ("data", ctypes.POINTER(ctypes.c_uint8)),
        ("size", ctypes.c_size_t),
    ]


TqdContextPtr = ctypes.c_void_p


def find_shared_library(build_dir: Path) -> Path:
    system = platform.system()
    if system == "Windows":
        candidates = [
            build_dir / "tqdf.dll",
            build_dir / "Release" / "tqdf.dll",
            build_dir / "Debug" / "tqdf.dll",
            build_dir / "bin" / "tqdf.dll",
        ]
    elif system == "Darwin":
        candidates = [
            build_dir / "libtqdf.dylib",
            build_dir / "Release" / "libtqdf.dylib",
            build_dir / "Debug" / "libtqdf.dylib",
        ]
    else:
        candidates = [
            build_dir / "libtqdf.so",
            build_dir / "Release" / "libtqdf.so",
            build_dir / "Debug" / "libtqdf.so",
        ]

    for path in candidates:
        if path.is_file():
            return path

    pattern = "*.dll" if system == "Windows" else "*.dylib" if system == "Darwin" else "libtqdf*.so*"
    found = sorted(build_dir.rglob(pattern))
    if found:
        return found[0]

    raise FileNotFoundError(f"Paylaşımlı kütüphane bulunamadı: {build_dir}")


def load_tqdf_library(lib_path: Path) -> ctypes.CDLL:
    lib = ctypes.CDLL(str(lib_path))

    lib.tqd_ctx_create.argtypes = []
    lib.tqd_ctx_create.restype = TqdContextPtr

    lib.tqd_ctx_destroy.argtypes = [TqdContextPtr]
    lib.tqd_ctx_destroy.restype = None

    lib.tqd_last_error.argtypes = [TqdContextPtr]
    lib.tqd_last_error.restype = ctypes.c_char_p

    lib.tqd_buffer_free.argtypes = [ctypes.POINTER(TqdBuffer)]
    lib.tqd_buffer_free.restype = None

    lib.tqd_validate_tqd_buffer.argtypes = [
        TqdContextPtr,
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
    ]
    lib.tqd_validate_tqd_buffer.restype = ctypes.c_int

    lib.tqd_convert_tqd_buffer_to_json_buffer.argtypes = [
        TqdContextPtr,
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
        ctypes.c_int,
        ctypes.POINTER(TqdBuffer),
    ]
    lib.tqd_convert_tqd_buffer_to_json_buffer.restype = ctypes.c_int

    lib.tqd_convert_tqd_buffer_to_tqb_buffer.argtypes = [
        TqdContextPtr,
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
        ctypes.POINTER(TqdBuffer),
    ]
    lib.tqd_convert_tqd_buffer_to_tqb_buffer.restype = ctypes.c_int

    lib.tqd_convert_tqb_buffer_to_tqd_buffer.argtypes = [
        TqdContextPtr,
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
        ctypes.c_int,
        ctypes.POINTER(TqdBuffer),
    ]
    lib.tqd_convert_tqb_buffer_to_tqd_buffer.restype = ctypes.c_int
    
    lib.tqd_convert_json_buffer_to_tqd_buffer.argtypes = [
        TqdContextPtr,
        ctypes.POINTER(ctypes.c_uint8),
        ctypes.c_size_t,
        ctypes.c_int,
        ctypes.POINTER(TqdBuffer),
    ]
    lib.tqd_convert_json_buffer_to_tqd_buffer.restype = ctypes.c_int

    lib.tqd_abi_version.argtypes = []
    lib.tqd_abi_version.restype = ctypes.c_uint32

    return lib


class TestTqdBufferCtypes(unittest.TestCase):
    TQD_OK = 0

    @classmethod
    def setUpClass(cls) -> None:
        env_lib = os.environ.get("TQDF_SHARED_LIB")
        if env_lib:
            lib_path = Path(env_lib)
        else:
            repo_root = Path(__file__).resolve().parent.parent.parent
            build_dir = Path(os.environ.get("TQDF_BUILD_DIR", repo_root / "build"))
            lib_path = find_shared_library(build_dir)

        cls.lib = load_tqdf_library(lib_path)

    def setUp(self) -> None:
        self.ctx = self.lib.tqd_ctx_create()
        self.assertIsNotNone(self.ctx, "tqd_ctx_create() NULL döndü")

    def tearDown(self) -> None:
        if getattr(self, "ctx", None):
            self.lib.tqd_ctx_destroy(self.ctx)
            self.ctx = None

    def _to_byte_array(self, payload: bytes):
        arr = (ctypes.c_uint8 * len(payload)).from_buffer_copy(payload)
        return arr, len(payload)

    def test_abi_version(self) -> None:
        version = self.lib.tqd_abi_version()
        self.assertGreaterEqual(version, 2)
    
    def test_json_buffer_to_tqd_buffer_roundtrip(self) -> None:
        sample_json = json.dumps({
            "meta": {
                "name": "tqdf",
                "version": 2,
                "enabled": True,
            }
        }).encode("utf-8")
        json_arr, json_size = self._to_byte_array(sample_json)

        out_tqd = TqdBuffer()
        status_tqd = self.lib.tqd_convert_json_buffer_to_tqd_buffer(
            self.ctx,
            json_arr,
            json_size,
            1,
            ctypes.byref(out_tqd),
        )
        try:
            self.assertEqual(status_tqd, self.TQD_OK, self._last_error())
            self.assertTrue(bool(out_tqd.data), "TQD çıktı buffer data işaretçisi NULL")
            self.assertGreater(out_tqd.size, 0, "TQD çıktı buffer boyutu 0")

            val_status = self.lib.tqd_validate_tqd_buffer(
                self.ctx, out_tqd.data, out_tqd.size
            )
            self.assertEqual(val_status, self.TQD_OK, self._last_error())

            out_json = TqdBuffer()
            status_json = self.lib.tqd_convert_tqd_buffer_to_json_buffer(
                self.ctx,
                out_tqd.data,
                out_tqd.size,
                2,
                ctypes.byref(out_json),
            )
            try:
                self.assertEqual(status_json, self.TQD_OK, self._last_error())
                parsed = json.loads(
                    ctypes.string_at(out_json.data, out_json.size).decode("utf-8")
                )
                self.assertIn("meta", parsed)
            finally:
                self.lib.tqd_buffer_free(ctypes.byref(out_json))
        finally:
            self.lib.tqd_buffer_free(ctypes.byref(out_tqd))

        self.assertFalse(bool(out_tqd.data))
        self.assertEqual(out_tqd.size, 0)
        
    def test_null_and_zero_size_buffer_returns_invalid_arg(self) -> None:
            empty = (ctypes.c_uint8 * 0)()
            cases = [
                ("null_tqd", None, 0),
                ("zero_size_tqd", empty, 0),
            ]

            for label, ptr, size in cases:
                with self.subTest(case=label):
                    out_json = TqdBuffer()
                    rc_json = self.lib.tqd_convert_tqd_buffer_to_json_buffer(
                        self.ctx, ptr, size, 2, ctypes.byref(out_json)
                    )
                    self.assertNotEqual(rc_json, self.TQD_OK)
                    self.assertFalse(bool(out_json.data))
                    self.assertEqual(out_json.size, 0)
                    self.assertTrue(len(self._last_error()) > 0)

                    out_tqb = TqdBuffer()
                    rc_tqb = self.lib.tqd_convert_tqd_buffer_to_tqb_buffer(
                        self.ctx, ptr, size, ctypes.byref(out_tqb)
                    )
                    self.assertNotEqual(rc_tqb, self.TQD_OK)
                    self.assertFalse(bool(out_tqb.data))
                    self.assertEqual(out_tqb.size, 0)
                    self.assertTrue(len(self._last_error()) > 0)
    def test_tqd_buffer_to_json_buffer_roundtrip(self) -> None:
        sample_tqd = (
            b"[meta]\n"
            b'string name : "tqdf"\n'
            b"int version : 2\n"
            b"bool enabled : true\n"
            b"[end]\n"
        )
        arr, size = self._to_byte_array(sample_tqd)

        val_status = self.lib.tqd_validate_tqd_buffer(self.ctx, arr, size)
        self.assertEqual(val_status, self.TQD_OK, self._last_error())

        out_json = TqdBuffer()
        status = self.lib.tqd_convert_tqd_buffer_to_json_buffer(
            self.ctx, arr, size, 2, ctypes.byref(out_json)
        )
        try:
            self.assertEqual(status, self.TQD_OK, self._last_error())
            self.assertTrue(bool(out_json.data))
            self.assertGreater(out_json.size, 0)
            parsed = json.loads(ctypes.string_at(out_json.data, out_json.size).decode("utf-8"))
            self.assertIn("meta", parsed)
        finally:
            self.lib.tqd_buffer_free(ctypes.byref(out_json))

    def test_tqd_buffer_to_tqb_buffer_to_tqd_buffer_roundtrip(self) -> None:
        sample_tqd = (
            b"[meta]\n"
            b'string name : "tqdf"\n'
            b"int version : 2\n"
            b"bool enabled : true\n"
            b"[end]\n"
        )
        arr, size = self._to_byte_array(sample_tqd)

        out_bin = TqdBuffer()
        status_bin = self.lib.tqd_convert_tqd_buffer_to_tqb_buffer(
            self.ctx, arr, size, ctypes.byref(out_bin)
        )
        try:
            self.assertEqual(status_bin, self.TQD_OK, self._last_error())
            self.assertTrue(bool(out_bin.data))
            self.assertGreater(out_bin.size, 0)

            out_tqd = TqdBuffer()
            status_tqd = self.lib.tqd_convert_tqb_buffer_to_tqd_buffer(
                self.ctx, out_bin.data, out_bin.size, 1, ctypes.byref(out_tqd)
            )
            try:
                self.assertEqual(status_tqd, self.TQD_OK, self._last_error())
                self.assertTrue(bool(out_tqd.data))
                self.assertGreater(out_tqd.size, 0)

                text = ctypes.string_at(out_tqd.data, out_tqd.size).decode("utf-8")
                self.assertIn("[meta]", text)
                self.assertIn("tqdf", text)

                val_status = self.lib.tqd_validate_tqd_buffer(
                    self.ctx, out_tqd.data, out_tqd.size
                )
                self.assertEqual(val_status, self.TQD_OK, self._last_error())
            finally:
                self.lib.tqd_buffer_free(ctypes.byref(out_tqd))
        finally:
            self.lib.tqd_buffer_free(ctypes.byref(out_bin))

    def test_invalid_tqd_buffer_sets_last_error(self) -> None:
        broken_tqd = b"[broken_section\nint x : \n"
        arr, size = self._to_byte_array(broken_tqd)

        out_json = TqdBuffer()
        status = self.lib.tqd_convert_tqd_buffer_to_json_buffer(
            self.ctx, arr, size, 2, ctypes.byref(out_json)
        )
        try:
            self.assertNotEqual(status, self.TQD_OK)
            self.assertTrue(len(self._last_error()) > 0)
        finally:
            self.lib.tqd_buffer_free(ctypes.byref(out_json))

    def _last_error(self) -> str:
        ptr = self.lib.tqd_last_error(self.ctx)
        return ptr.decode("utf-8", errors="replace") if ptr else ""


if __name__ == "__main__":
    unittest.main(verbosity=2)