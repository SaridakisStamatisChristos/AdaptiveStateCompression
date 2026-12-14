import hashlib
import tempfile
import unittest
import zipfile
from pathlib import Path
from package_rc import make, verify, VERSION, validate_name

class PackageTests(unittest.TestCase):
    def setUp(self):
        self.temp = tempfile.TemporaryDirectory()
        self.root = Path(self.temp.name)
        self.stage = self.root / "stage"
        paths = ["include/asc/aa.hpp", "include/asc/diagram.hpp", "include/asc/asc.hpp",
                 "lib/cmake/ASC/ASCConfig.cmake"]
        paths += ["share/asc/" + p for p in ("README.md", "CHANGELOG.md", "CITATION.cff",
                    "THIRD_PARTY_NOTICES.md", "LICENSE-STATUS.md", "V16-RC1-RELEASE.md", "VERSION", "LICENSE")]
        for n in paths:
            p = self.stage / n
            p.parent.mkdir(parents=True, exist_ok=True)
            p.write_bytes((VERSION + "\n").encode() if n.endswith("/VERSION") else b"MIT License\n" if n.endswith("/LICENSE") else b"fixture\n")
    def tearDown(self):
        self.temp.cleanup()
    def test_determinism(self):
        a,b = self.root/"a.zip", self.root/"b.zip"
        make(self.stage,a,"a"*40)
        make(self.stage,b,"a"*40)
        self.assertEqual(a.read_bytes(),b.read_bytes())
        verify(a)
    def test_missing_header(self):
        (self.stage/"include/asc/aa.hpp").unlink()
        with self.assertRaises(ValueError):
            make(self.stage,self.root/"a.zip","a"*40)
    def test_missing_license(self):
        (self.stage/"share/asc/LICENSE").unlink()
        with self.assertRaises(ValueError):
            make(self.stage,self.root/"a.zip","a"*40)
    def test_bad_path(self):
        for path in ("../escape","/absolute","C:/drive","a\\b","a/../b","a//b"):
            with self.assertRaises(ValueError):
                validate_name(path)
    def test_tamper(self):
        a,b = self.root/"a.zip", self.root/"b.zip"
        make(self.stage,a,"a"*40)
        with zipfile.ZipFile(a) as src, zipfile.ZipFile(b,"w") as dst:
            for n in src.namelist():
                dst.writestr(n,b"tampered" if n=="include/asc/aa.hpp" else src.read(n))
        with self.assertRaises(ValueError):
            verify(b)
    def test_invalid_commit(self):
        with self.assertRaises(ValueError):
            make(self.stage,self.root/"a.zip","bad")
    def test_refuse_overwrite(self):
        a=self.root/"a.zip"
        make(self.stage,a,"a"*40)
        with self.assertRaises(FileExistsError):
            make(self.stage,a,"a"*40)
    def test_unexpected_payload(self):
        (self.stage/"outside").write_text("unexpected")
        with self.assertRaises(ValueError):
            make(self.stage,self.root/"a.zip","a"*40)

if __name__ == "__main__":
    unittest.main()
