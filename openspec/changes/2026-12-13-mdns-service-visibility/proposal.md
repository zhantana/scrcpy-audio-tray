# Proposal: Expose discovered ADB mDNS services

## Why

The asynchronous discovery coordinator already queries `adb mdns services` and retains typed service-instance and endpoint data, but the desktop UI only displays `adb devices -l` records. Wireless debugging services that have been advertised but not yet connected can therefore be invisible to the user.

## Scope

- Expose parsed mDNS service instances and endpoints as a separate read-only AppController model.
- Display the service instance, service type and endpoint in a distinct QML section.
- Preserve the distinction between connected/known ADB devices and merely advertised services.
- Keep this phase read-only: do not pair, connect, disconnect or start a forwarding session.
- Preserve mDNS failure as an optional diagnostic without discarding a successful device list.

## Non-goals

- No automatic pairing or connection.
- No pairing-code storage or handling.
- No change to ADB server ownership policy.
- No claim of real Wi-Fi discovery until tested with real Platform Tools and a phone.
