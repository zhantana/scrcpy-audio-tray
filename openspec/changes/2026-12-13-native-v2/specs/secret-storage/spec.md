# Secret storage and migration specification

## Requirement: Protected credential persistence

PINs and other reusable credentials MUST NOT be stored in plaintext JSON, INI, XML, logs, crash dumps or support bundles.

### Scenario: Save a PIN
- GIVEN the user explicitly enables PIN persistence
- WHEN the PIN is saved
- THEN it MUST be protected with Windows Credential Manager or DPAPI using a documented user/machine scope
- AND ordinary configuration files MUST contain only a non-secret reference or presence flag.

### Scenario: Do not persist a PIN
- GIVEN the user declines credential persistence
- WHEN the unlock workflow completes
- THEN the PIN MUST remain in memory only for the minimum required operation
- AND MUST be cleared from application-owned buffers as soon as practical.

### Scenario: Migrate legacy plaintext PIN
- GIVEN a legacy `device-pin.json` file exists
- WHEN the new version detects it
- THEN it MUST NOT silently import or delete the file
- AND MUST explain the risk and request explicit consent before protected migration
- AND MUST preserve a recoverable backup until migration is verified.

### Scenario: Forget credentials
- WHEN the user chooses to forget saved credentials
- THEN the protected credential entry MUST be removed
- AND logs and UI MUST confirm completion without displaying the secret.

## Requirement: Secret redaction

The application MUST redact credentials, pairing codes and PIN material from logs, telemetry, exception messages and support bundles.

### Scenario: Diagnostic export
- WHEN a support bundle is generated
- THEN it MUST exclude secret values and redact sensitive command arguments
- AND the user MUST be able to inspect the bundle before sharing it.
