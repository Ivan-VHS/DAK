package org.ivanvhs.dakshell

internal data class LauncherEntry(val label: String, val packageName: String)

internal fun filterLauncherEntries(entries: List<LauncherEntry>, query: String): List<LauncherEntry> =
    entries.filter { it.label.contains(query, ignoreCase = true) }