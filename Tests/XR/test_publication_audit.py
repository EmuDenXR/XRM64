import importlib.util
from pathlib import Path
import unittest
ROOT = Path(__file__).resolve().parents[2]
spec = importlib.util.spec_from_file_location("audit", ROOT/"Tools/Release/audit_publication.py")
m = importlib.util.module_from_spec(spec); spec.loader.exec_module(m)
class PublicationAudit(unittest.TestCase):
    def test_private_paths(self):
        for path in ["game.z64", "USER/save.ST12", "foo/RenderTraces/frame.jsonl", ".env.local", "foo/key.pem", "../outside.txt", "/absolute", "Tests/XR/results/frame.json", "foo/game.apk"]:
            self.assertIsNotNone(m.path_issue(path), path)
    def test_source_allowed(self):
        for path in ["Source/game.cpp", "docs/example.md", "Source/3rdParty/vosk-api/model.zip", "LICENSE"]:
            self.assertIsNone(m.path_issue(path), path)
    def test_secret_redaction(self):
        # Construct synthetic patterns; no real credentials are stored.
        values = [b"ghp_"+b"x"*36, b"github_pat_"+b"x"*60, b"AKIA"+b"A"*16, b"sk-"+b"x"*45, b"-----BEGIN "+b"PRIVATE KEY-----"]
        for value in values:
            labels=list(m.secret_findings(value)); self.assertTrue(labels)
            self.assertNotIn(value.decode(), str(labels))
    def test_no_plain_text_false_positive(self):
        self.assertEqual(list(m.secret_findings(b"RMG_XR_API setting: https://github.com/Drm1986/XRMG64")),[])
if __name__ == "__main__":unittest.main()
