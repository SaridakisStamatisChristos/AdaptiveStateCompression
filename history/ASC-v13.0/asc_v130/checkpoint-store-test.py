#!/usr/bin/env python3
import concurrent.futures
import hashlib
from pathlib import Path
import subprocess
import sys
import tempfile
import unittest
import checkpoint_store as cas


class StoreTest(unittest.TestCase):
    def test_roundtrip(self):
        with tempfile.TemporaryDirectory() as td:
            d = Path(td)
            original = d / "source.bin"
            subprocess.run([sys.argv[1], "write", str(original)], check=True)
            data = original.read_bytes()
            key = hashlib.sha256(data[:-32]).hexdigest()
            self.assertEqual(cas.address(data), key)
            with concurrent.futures.ThreadPoolExecutor(max_workers=8) as pool:
                self.assertEqual(list(pool.map(lambda _: cas.put(d / "objects", data), range(32))), [key]*32)
            self.assertEqual(len(list((d / "objects").glob("*.ascchk"))), 1)
            restored = d / "restored.bin"
            cas.atomic_create(restored, cas.get(d / "objects", key))
            subprocess.run([sys.argv[1], "read", str(restored)], check=True)
            self.assertEqual(restored.read_bytes(), data)
            with self.assertRaises(FileExistsError):
                cas.atomic_create(restored, data)
            with self.assertRaises(ValueError):
                cas.get(d / "objects", "../../etc/passwd")
            with self.assertRaises(ValueError):
                cas.put(d / "objects", data[:-1])
            object_file = cas.object_path(d / "objects", key)
            object_file.write_bytes(data[:-1] + bytes([data[-1] ^ 1]))
            with self.assertRaises(ValueError):
                cas.get(d / "objects", key)
            with self.assertRaises(ValueError):
                cas.put(d / "objects", data)


if __name__ == "__main__":
    if len(sys.argv) != 2:
        raise SystemExit("usage: checkpoint-store-test.py /path/to/checkpoint-demo")
    unittest.main(argv=[sys.argv[0]])
