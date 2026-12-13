# Device identity and discovery specification

## Requirement: Stable device identity

The application MUST distinguish device identity from display metadata. Model name, manufacturer, Android version and user alias MUST NOT be used as unique identity keys.

### Scenario: Two phones with the same model
- GIVEN two physical phones report the same model string
- WHEN both are visible through ADB or mDNS
- THEN both MUST remain independently selectable
- AND neither record may be removed solely because its model matches the other.

### Scenario: Duplicate transport records
- GIVEN one physical phone is visible through more than one transport or service record
- WHEN the discovery layer evaluates possible duplicates
- THEN it MUST require a strong correlation signal such as ADB transport identity or a validated mDNS service-to-endpoint relationship
- AND uncertain records MUST remain separate with a diagnostic rather than being merged speculatively.

### Scenario: Transport changes
- GIVEN a phone transitions from Wi-Fi ADB to USB ADB
- WHEN the transport changes
- THEN the application MUST preserve the logical device identity only when a verified correlation exists
- AND MUST keep the selected-device preference separate from the current transport endpoint.

## Requirement: Explicit ADB target isolation

Every device-scoped ADB operation MUST target an explicit current transport endpoint and MUST NOT rely on implicit device selection.

### Scenario: Multiple devices connected
- GIVEN more than one ADB device is online
- WHEN an operation is issued
- THEN it MUST include the selected endpoint/serial or a validated transport identifier
- AND it MUST NOT use implicit first-device or emulator selection.

### Scenario: Stale endpoint
- GIVEN the selected endpoint disappears or is replaced
- WHEN an operation is issued
- THEN the operation MUST fail with a stale-device diagnostic
- AND MUST NOT silently run against another device.

## Requirement: Explainable device discovery

The application MUST preserve enough discovery metadata to explain why a device is shown, hidden, connected or treated as a duplicate.

### Scenario: Discovery record
- WHEN a USB, ADB Wi-Fi or mDNS record is discovered
- THEN the domain model MUST retain its source, endpoint, transport state and observation time
- AND user-facing labels MUST remain separate from identity keys.

### Scenario: Ambiguous correlation
- WHEN duplicate correlation is inconclusive
- THEN the application MUST prefer showing two records over hiding a potentially distinct physical device
- AND diagnostics MUST record the correlation evidence without exposing sensitive pairing credentials.
