import unittest

from oplage_app import TEXT_SIZE_MAX, TEXT_SIZE_MIN, bounded_text_size


class ReportTextZoomTests(unittest.TestCase):
    def test_report_text_zoom_stays_within_readable_limits(self):
        self.assertEqual(bounded_text_size(10, 1), 11)
        self.assertEqual(bounded_text_size(10, -1), 9)
        self.assertEqual(bounded_text_size(TEXT_SIZE_MAX, 1), TEXT_SIZE_MAX)
        self.assertEqual(bounded_text_size(TEXT_SIZE_MIN, -1), TEXT_SIZE_MIN)

    def test_report_text_zoom_clamps_large_steps(self):
        self.assertEqual(bounded_text_size(10, 100), TEXT_SIZE_MAX)
        self.assertEqual(bounded_text_size(10, -100), TEXT_SIZE_MIN)


if __name__ == "__main__":
    unittest.main()
