from pathlib import Path
import unittest


REPOSITORY_ROOT = Path(__file__).resolve().parents[1]


class AudioDomainBoundaryTests(unittest.TestCase):
    def test_pytyliki_does_not_register_audio_dsp_sources(self) -> None:
        cmake = (REPOSITORY_ROOT / "CMakeLists.txt").read_text(encoding="utf-8")
        retired_references = (
            "pytyliki_audio_dsp",
            "src/audio_dsp.c",
            "src/audio_dsp.h",
            "src/audio_genre.c",
            "src/audio_genre.h",
        )

        for reference in retired_references:
            with self.subTest(reference=reference):
                self.assertNotIn(reference, cmake)


if __name__ == "__main__":
    unittest.main()
