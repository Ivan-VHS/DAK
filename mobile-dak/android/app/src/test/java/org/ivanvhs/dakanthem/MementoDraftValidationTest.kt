package org.ivanvhs.dakanthem

import org.junit.Assert.assertEquals
import org.junit.Assert.assertNull
import org.junit.Test

class MementoDraftValidationTest {
    @Test fun requiresNonBlankTitle() {
        assertEquals("A title is required.", MementoDraftValidation.error("  ", "", ""))
    }

    @Test fun enforcesUtf8ByteLimits() {
        assertNull(MementoDraftValidation.error("Заметка", "Контекст", ""))
        assertEquals(
            "Title exceeds the 240-byte RIFT limit.",
            MementoDraftValidation.error("я".repeat(121), "", "")
        )
        assertEquals(
            "Body exceeds the 2,048-byte RIFT limit.",
            MementoDraftValidation.error("Valid", "я".repeat(1025), "")
        )
    }

    @Test fun validatesRelativeDeadlines() {
        assertNull(MementoDraftValidation.error("Task", "", "24"))
        assertEquals(
            "Deadline must be between 1 hour and 1 year.",
            MementoDraftValidation.error("Task", "", "0")
        )
        assertEquals(
            "Deadline must be a whole number of hours.",
            MementoDraftValidation.error("Task", "", "later")
        )
    }

    @Test fun blocksUnsupportedControlCharacters() {
        assertEquals(
            "Text contains an unsupported control character.",
            MementoDraftValidation.error("Bad\u0001Title", "", "")
        )
    }
}
