# DriverStudio Motor Workbench Redesign Design

## 1. Summary

This design reshapes the current `DriverStudio` UI into a focused motor debugging workbench without rewriting the existing transport/protocol foundation.

The target direction is:

- keep the current `DriverStudio` codebase as the base
- redesign the UI into an `A-type focused side-console` workflow
- make `Motor Control` a protocol-independent business workbench
- split `Waveform` and `Diagnostics` into separate first-level work areas
- add the useful parts of the old Qt project:
  - three-loop tuning
  - motion command entry
  - start/stop actions
  - 6-channel waveform workflow
  - waveform export
- preserve room to grow later from `B` capability level to `C`

This is a `B-level` first implementation:

- one motor only
- no multi-axis UI
- business-oriented motor control first
- low-level protocol tools moved into diagnostics

Reference prototype created during brainstorming:

- `F:\DriverStudio\motor-workbench-prototype.html`

## 2. Goals

### 2.1 Product goals

- Make the UI feel like a professional motor debugging workbench instead of a mixed toolbox.
- Reduce cognitive load by showing only the controls relevant to the current task.
- Keep the motor control experience stable across `RS485 / CAN / EtherCAT`.
- Reuse the current architecture so the redesign is evolutionary, not destructive.

### 2.2 Functional goals

The redesign must support:

- session connection and transport configuration
- protocol-independent motor business actions
- three-loop parameter tuning
- motion command entry and execution
- independent waveform monitoring with `JustFloat`
- ordinary serial log/print debugging
- diagnostic access for expert operations
- theme accent customization
- iconized first-level navigation using the original DS `huadao` style assets

### 2.3 Non-goals for the first implementation

- no multi-motor or device selector
- no script automation system
- no batch parameter programming flow
- no full fault history center
- no replacement of the current service/transport architecture

## 3. Current Pain Points

The current UI has valuable infrastructure but weak task separation.

Observed issues:

- left-side entry clicks expose too many unrelated controls at once
- motor business actions are too tightly mixed with a specific communication page
- waveform, diagnostics, and business control are not cleanly separated
- the UI surface is stronger than the old project, but the old project still contains servo-specific business flows missing from the new one

The old project is not a better platform, but it does contain useful motor-debugging task flows:

- three-loop tuning entry
- motion-mode-specific command entry
- start/stop action flow
- 6-channel waveform workflow
- waveform export

## 4. Design Principles

- Business-first UI: users should operate the motor with business language, not protocol language.
- Focused workspace: the current task should own the right-side control surface.
- Stable center canvas: the main status area should not constantly reconfigure itself on every navigation action.
- Protocol abstraction: transport details should sit under motor business logic, not leak into the main workbench.
- Evolution over rewrite: preserve the current codebase and refactor the shell around it.

## 5. High-Level UX Structure

The redesign uses a three-zone shell:

### 5.1 Left rail

A fixed first-level icon rail with DS-style image assets.

First-level entries:

- `Connection`
- `Motor Control`
- `Waveform`
- `Diagnostics`
- `Logs / Alarms`
- `Workspace / Settings`

Behavior:

- only one first-level workspace is active at a time
- clicking an active item keeps focus on that workspace instead of expanding multiple unrelated tools
- navigation is icon-first, with short labels

### 5.2 Center area

A stable main status area that remains visually continuous across workspace switches.

It contains:

- key telemetry cards
- connection / enable / motion / fault state
- speed / position / current overview
- core dashboard widgets already present in `DriverStudio`
- waveform-major layout only when the user explicitly enters the waveform workspace

### 5.3 Right panel

A focused workspace-specific control panel.

Examples:

- `Connection`: bus/session controls only
- `Motor Control`: motor business actions and tuning only
- `Waveform`: channel selection, source mode, recording/export controls
- `Diagnostics`: low-level protocol tools only

This replaces the current behavior where the user can effectively see too many unrelated controls at once.

## 6. Workspace Definitions

### 6.1 Connection

Purpose:

- create and manage the active session

Contains:

- bus type selection
- port/channel selection
- baud rate / bitrate / NIC configuration
- device address / node ID
- connect / disconnect
- connection health summary

Does not contain:

- motor actions
- waveform controls
- raw protocol tools

### 6.2 Motor Control

Purpose:

- provide a protocol-independent motor workbench

This is the main business page and must use business language only.

Contains:

- top status strip
  - connection state
  - enable state
  - current control mode
  - speed / position / current
  - fault summary
- quick actions
  - enable
  - disable
  - stop motion
  - clear fault
  - set zero
  - optional homing later
- main business tabs
  - `Motion Commands`
  - `Three-Loop Tuning`
  - `Parameter Presets`

Does not contain:

- register addresses
- object dictionary indexes
- raw frames
- generic protocol send widgets

### 6.3 Waveform

Purpose:

- provide a dedicated waveform workspace

Contains:

- 6 default channels matching the old workflow
- per-channel visible toggle
- clear waveform
- auto-rescale
- start/stop acquisition
- export captured data
- waveform source mode selection

Waveform source modes:

- `Device Feedback`
- `JustFloat Serial Stream`

Internal design constraint:

- user-facing interaction defaults to 6 channels
- internal channel model must remain extensible beyond 6

### 6.4 Diagnostics

Purpose:

- host all expert-level low-level tools

Contains:

- ordinary serial debugging/log viewing
- TX/RX raw frame monitor
- register read/write
- CANopen object operations
- expert command helper
- HEX/text send utilities if needed

This workspace absorbs the low-level tools currently mixed too closely with business control.

### 6.5 Logs / Alarms

Purpose:

- separate operational event history and fault awareness from live control

Contains:

- event log
- warning/error timeline
- current alarm summary
- later growth path for fault history

### 6.6 Workspace / Settings

Purpose:

- preserve the current strengths of `DriverStudio`

Contains:

- workspace save/load/reset
- theme selection
- theme accent selection
- UI preferences

## 7. Motor Control Detail Design

### 7.1 Motion Commands tab

Purpose:

- replace the old project's mode-specific motion command entry with a cleaner unified business form

Fields:

- target position
- target speed
- target current
- acceleration
- deceleration
- run time

Actions:

- start motion
- stop motion

Behavior:

- the active control mode determines which fields are primary
- unsupported actions are disabled with explanation
- the user never sees protocol-specific command codes here

### 7.2 Three-Loop Tuning tab

Purpose:

- bring in the useful old-project tuning workflow

Groups:

- current loop
  - `Kp`
  - `Ki`
  - `Kf`
- speed loop
  - `Kp`
  - `Ki`
  - `Kf`
- position loop
  - `Kp`
  - `velocity feedforward`
  - `acceleration feedforward`

Later optional advanced expansion:

- position loop advanced section
  - LADRC parameters from the old project
  - hidden behind an explicit advanced toggle

First-version rule:

- do not dump all advanced parameters into the default view
- keep the default tuning page concise and readable

### 7.3 Parameter Presets tab

Purpose:

- give the user a reusable tuning workflow without implementing the full future parameter system yet

Contains:

- load preset
- save current parameters as preset
- read current parameters
- apply current staged parameters

Future growth path:

- local parameter files
- compare current vs file
- rollback to last applied set

## 8. Waveform and JustFloat Design

### 8.1 Default waveform interaction

The user experience should match the old project's expectations:

- 6 channels visible by default in the workflow model
- channel on/off toggles
- clear
- rescale
- save/export

### 8.2 Extensibility

The implementation must not hard-code the app forever to exactly 6 channels.

Required internal behavior:

- default visible set is 6 channels
- channel data model supports more channels later
- the UI can later expose more channels without rewriting waveform foundations

### 8.3 JustFloat boundary

`JustFloat` is only for waveform acquisition.

It is not the primary general debug protocol.

That means:

- waveform page may subscribe to a `JustFloat` serial stream
- diagnostics page still supports ordinary serial text/log/print viewing
- raw print logs and float waveform transport remain separate concerns

## 9. Icons and Theme Design

### 9.1 Icons

Requirement:

- left-side first-level entries use formal icons
- icon resources should reuse the original DS `huadao` style assets where applicable

Behavior:

- icons identify workspaces
- iconography is stable and not duplicated excessively in control content

### 9.2 Themes

The approved visual direction is the current deep engineering style from the prototype, not a generic flat redesign.

First version theme model:

- keep the existing engineering-dark base style
- add user-selectable accent color variants

Suggested first accent variants:

- engineering green
- orange
- blue
- red

This is intentionally simpler than a full custom theme editor.

## 10. Architecture Changes

The redesign should preserve the existing transport/protocol stack and insert a business layer above it.

### 10.1 Keep existing layers

Preserve:

- `SessionService`
- `TransportFactory`
- `ProtocolAdapterFactory`
- existing transport classes
- existing protocol adapters
- current dashboard and waveform foundations where reusable

### 10.2 Add business layer

Add:

- `MotorControlService`
  - protocol-independent motor business actions
- `MotorProtocolProfile`
  - maps business actions into transport/protocol-specific commands
- `DiagnosticService` or equivalent separation
  - owns low-level debug behavior outside motor business UI

### 10.3 Why this is needed

Without this layer, the UI keeps binding motor operations to a specific bus page.

With this layer:

- `Motor Control` remains stable as a business workspace
- transport and protocol become implementation details
- later `CAN` and `EtherCAT` can attach without rewriting the workbench concept

## 11. Data Flow

### 11.1 Business action flow

`Motor Control UI`

-> `MotorControlService`

-> `MotorProtocolProfile`

-> `SessionService`

-> `ProtocolAdapter`

-> `Transport`

### 11.2 Diagnostic flow

`Diagnostics UI`

-> low-level diagnostic command builder

-> `SessionService`

-> protocol/transport

### 11.3 Waveform flow

Two supported flows:

- device feedback mode
  - live business/session data becomes waveform samples
- `JustFloat` mode
  - serial float stream feeds waveform parser directly into waveform channels

## 12. Error Handling

### 12.1 User-facing behavior

- business workspaces must explain unavailable actions in business terms
- protocol-specific error detail is shown in diagnostics/logs, not forced into every business interaction
- start/stop/enable/tuning operations must surface success/failure feedback immediately

### 12.2 Capability handling

Because the workbench is protocol-independent, unsupported features must be handled explicitly:

- disabled controls for unsupported capabilities
- short reason text
- no hidden failure where the button appears available but silently does nothing

### 12.3 Session separation

- disconnected session disables business operations
- waveform and diagnostics may still show historical or passive content
- connection failures remain owned by the connection workspace and logs

## 13. Testing Strategy

### 13.1 UI shell tests

Verify:

- first-level workspace switching
- only the active right-side panel is visible
- center dashboard remains stable across workspace changes

### 13.2 Motor business tests

Verify:

- business actions dispatch correct profile operations
- unsupported capabilities disable controls correctly
- control mode switching updates visible interaction state correctly

### 13.3 Waveform tests

Verify:

- 6 default channels behave like the old workflow
- channel visibility toggles work
- `JustFloat` input produces channel samples
- waveform export path works

### 13.4 Diagnostics tests

Verify:

- serial text log monitoring remains usable
- raw TX/RX capture still works
- low-level tools remain outside the motor business workspace

### 13.5 Regression tests

Verify that the redesign does not regress:

- session connection
- current RS485 real-link path
- logging
- workspace persistence
- theme switching

## 14. Implementation Strategy

This should be implemented as a staged refactor, not a single giant rewrite.

Recommended order:

1. Reshape the shell and workspace navigation
2. Separate diagnostics from business controls
3. Introduce `MotorControlService` and protocol profiles
4. Build the new motor control workspace
5. Rework waveform page into a dedicated 6-channel workspace with extensible model
6. Add `JustFloat` waveform support
7. Add theme accent switching and final icon integration

## 15. Open Future Expansion Path to C

The approved direction is `B now, expandable to C later`.

Likely future `C` growth points:

- multiple motors/devices
- richer fault history
- batch parameter compare/apply
- scripts or automation
- more advanced maintenance workspaces

This design supports that by:

- separating business control from low-level diagnostics
- keeping protocol-specific logic behind profiles
- keeping waveform as its own workspace
- preserving the current workspace/settings infrastructure

## 16. Final Decisions Locked During Brainstorming

- use the current `DriverStudio` codebase as the base
- redesign the UI instead of replacing the app
- adopt the focused side-console structure
- make `Motor Control` protocol-independent
- move low-level protocol tools into `Diagnostics`
- keep waveform separate from motor control
- keep ordinary serial debugging separate from `JustFloat`
- use `JustFloat` only for waveform input
- keep the old 6-channel waveform interaction as the default user model
- allow future channel expansion internally
- keep one motor only in the first version
- keep the approved dark engineering visual style
- add adjustable theme accent colors
- use DS-style `huadao` icons for the left navigation
