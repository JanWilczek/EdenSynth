# Use Cases

## Presets

### P.1 Save preset

1. User selects to save preset
1. User enters preset name
1. User confirms
1. Plugin saves preset to persistent storage

a. User preset with the given name already exists
    a-1. Plugin asks user whether they want to overwrite it
b. Factory preset with the given name already exists
    b-1. Disable saving with appropriate message ("Cannot overwrite factory presets")
c. User cancels saving
    c-1. The saving dialog is closed

Notes:
1. The name must be user friendly
1. Save format shall be JSON
1. Presets are user-editable
1. Disable user presets with the same name as factory preset
1. In the future, we will want to add metadata to presets (category, tags, etc.).

### P.2 Load preset

1. User selects preset
1. Plugin loads the preset

a. Preset data is corrupted.
    a-1. Try to fix the preset by restoring the missing parameter values as default.
b. User changes some parameter value
    b-1. An asterisk `*` is displayed next to preset name to indicate that parameter values differ from the preset ones
    b-2. This information must be persisted between project loads.
c. Preset file doesn't exist
    c-1. Appropriate message is displayed to the user
    c-2. Preset is removed from the list and the previous state is restored.
    
Notes:
1. Presets must be read at startup, but their parameter values don't have to be kept in memory; just IDs, names, and filenames (file storage class-only).

