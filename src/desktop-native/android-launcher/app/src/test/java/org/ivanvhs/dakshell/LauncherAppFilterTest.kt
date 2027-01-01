package org.ivanvhs.dakshell

import org.junit.Assert.assertEquals
import org.junit.Test

class LauncherAppFilterTest {
    @Test
    fun filtersLabelsWithoutCaseSensitivity() {
        val apps = listOf(
            LauncherEntry("Settings", "com.android.settings"),
            LauncherEntry("Camera", "com.android.camera"),
            LauncherEntry("Calculator", "com.android.calculator2")
        )

        assertEquals(listOf("Camera", "Calculator"), filterLauncherEntries(apps, "ca").map { it.label })
    }

    @Test
    fun emptyQueryKeepsAllEntries() {
        val apps = listOf(LauncherEntry("Settings", "com.android.settings"))
        assertEquals(apps, filterLauncherEntries(apps, ""))
    }
}