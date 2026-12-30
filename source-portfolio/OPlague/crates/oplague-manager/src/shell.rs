//! Quiet-by-default shell notification and grouping policy.
//! These are pure decisions; this crate does not register an OS tray icon or menu.

use std::collections::BTreeMap;

/// Severity assigned by a local diagnostic provider.
#[derive(Debug, Clone, Copy, PartialEq, Eq, PartialOrd, Ord)]
pub enum EventSeverity {
    /// Informational event.
    Info,
    /// Non-critical warning.
    Warning,
    /// Actionable critical event.
    Critical,
}

/// Shell preferences. All native shell adapters must honor these settings.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ShellPreferences {
    /// Whether file context-menu integration is enabled.
    pub context_menu_enabled: bool,
    /// Whether a resident status icon is enabled.
    pub tray_enabled: bool,
    /// Whether the compact quick panel is enabled.
    pub quick_panel_enabled: bool,
    /// Whether critical events may notify the user.
    pub critical_notifications_enabled: bool,
    /// Whether routine warnings may notify the user.
    pub routine_warnings_enabled: bool,
}

impl Default for ShellPreferences {
    fn default() -> Self {
        Self {
            context_menu_enabled: true,
            tray_enabled: true,
            quick_panel_enabled: true,
            critical_notifications_enabled: true,
            routine_warnings_enabled: false,
        }
    }
}

/// Active user activity that should suppress interruptions and disruptive restarts.
#[derive(Debug, Clone, Copy, PartialEq, Eq, Default)]
pub struct ActivityContext {
    /// Fullscreen app or game is active.
    pub fullscreen: bool,
    /// Presentation mode is active.
    pub presentation: bool,
    /// Voice/video call is active.
    pub call: bool,
    /// Audio/video capture or recording is active.
    pub recording: bool,
}

impl ActivityContext {
    /// Whether the user is in a context where notices should be deferred.
    pub fn should_defer(&self) -> bool {
        self.fullscreen || self.presentation || self.call || self.recording
    }
}

/// Result of the notification policy.
#[derive(Debug, Clone, Copy, PartialEq, Eq)]
pub enum NotificationDecision {
    /// Do not display this event.
    Suppress,
    /// Hold it until the active session is clear.
    Defer,
    /// Display a critical event.
    ShowCritical,
    /// Display an explicitly enabled warning.
    ShowWarning,
}

/// Decide whether a shell event should be visible right now.
pub fn notification_decision(
    severity: EventSeverity,
    preferences: &ShellPreferences,
    activity: &ActivityContext,
) -> NotificationDecision {
    if severity == EventSeverity::Info { return NotificationDecision::Suppress; }
    if severity == EventSeverity::Warning && !preferences.routine_warnings_enabled {
        return NotificationDecision::Suppress;
    }
    if severity == EventSeverity::Critical && !preferences.critical_notifications_enabled {
        return NotificationDecision::Suppress;
    }
    if activity.should_defer() { return NotificationDecision::Defer; }
    if severity == EventSeverity::Critical { NotificationDecision::ShowCritical }
    else { NotificationDecision::ShowWarning }
}

/// One incoming event to be grouped for the shell.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct ShellEvent {
    /// Device category used as a grouping key.
    pub category: String,
    /// User-facing device label.
    pub device_label: String,
    /// Event severity.
    pub severity: EventSeverity,
}

/// Grouped notification summary.
#[derive(Debug, Clone, PartialEq, Eq)]
pub struct GroupedShellEvent {
    /// Group category.
    pub category: String,
    /// Highest event severity in the group.
    pub severity: EventSeverity,
    /// Total number of events.
    pub event_count: u32,
    /// Up to three example device labels.
    pub examples: Vec<String>,
}

/// Group device events to avoid notification bursts on hot-plug storms.
pub fn group_shell_events(events: &[ShellEvent]) -> Vec<GroupedShellEvent> {
    let mut groups: BTreeMap<String, GroupedShellEvent> = BTreeMap::new();
    for event in events {
        let group = groups.entry(event.category.clone()).or_insert_with(|| GroupedShellEvent {
            category: event.category.clone(),
            severity: event.severity,
            event_count: 0,
            examples: Vec::new(),
        });
        group.event_count = group.event_count.saturating_add(1);
        group.severity = group.severity.max(event.severity);
        if group.examples.len() < 3 && !group.examples.contains(&event.device_label) {
            group.examples.push(event.device_label.clone());
        }
    }
    groups.into_values().collect()
}

#[cfg(test)]
mod tests {
    use super::*;

    #[test]
    fn routine_events_are_silent_by_default() {
        let result = notification_decision(EventSeverity::Warning, &ShellPreferences::default(), &ActivityContext::default());
        assert_eq!(result, NotificationDecision::Suppress);
    }

    #[test]
    fn critical_events_are_deferred_during_recording_or_fullscreen() {
        let activity = ActivityContext {
            recording: true,
            ..ActivityContext::default()
        };
        let result = notification_decision(
            EventSeverity::Critical,
            &ShellPreferences::default(),
            &activity,
        );
        assert_eq!(result, NotificationDecision::Defer);
    }

    #[test]
    fn hotplug_events_are_grouped_and_bounded() {
        let events = (0..8)
            .map(|index| ShellEvent {
                category: "usb".to_owned(),
                device_label: format!("USB device {index}"),
                severity: if index == 7 {
                    EventSeverity::Critical
                } else {
                    EventSeverity::Info
                },
            })
            .collect::<Vec<_>>();
        let grouped = group_shell_events(&events);
        assert_eq!(grouped.len(), 1);
        assert_eq!(grouped[0].event_count, 8);
        assert_eq!(grouped[0].examples.len(), 3);
        assert_eq!(grouped[0].severity, EventSeverity::Critical);
    }
}
