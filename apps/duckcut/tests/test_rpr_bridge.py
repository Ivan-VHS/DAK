import unittest

from duckcut.rpr_bridge import project_to_reaper_data, to_reaper_literal
from test_project import sample_project


class ReaperBridgeTests(unittest.TestCase):
    def test_project_is_lowered_to_the_documented_rpr_tuple(self):
        value = project_to_reaper_data(sample_project())
        self.assertEqual(value[0], "duckcut.project.v1")
        self.assertEqual(value[2:5], [1920, 1080, 30])
        self.assertEqual(value[5][0][3][0][0:3], ["clip-1", "video", "/media/shot.mp4"])
        self.assertEqual(value[6], ["mp4", "h264", "aac", 20, "medium"])

    def test_rpr_literal_uses_language_booleans_and_escaped_strings(self):
        literal = to_reaper_literal(["title: \"cut\"", True, False, [1.5, 2]])
        self.assertIn('"title: \\"cut\\""', literal)
        self.assertIn("true", literal)
        self.assertIn("false", literal)
        self.assertTrue(literal.startswith("["))


if __name__ == "__main__":
    unittest.main()
