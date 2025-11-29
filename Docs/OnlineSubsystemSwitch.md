# Switching Online Subsystem Providers

The lobby/session stack was written against the generic `IOnlineSession` interface, so you can swap the backend without refactoring gameplay code. Use the steps below to move from the current **Null** subsystem (LAN/IP play) to **Steam** or **Epic Online Services (EOS)**.

## Steam
1. Enable the Steam plugin and disable Null:
   - In `Moba.uproject`, set `OnlineSubsystemSteam` plugin `Enabled: true` and remove/disable `OnlineSubsystemNull`.
   - In `Config/DefaultEngine.ini` under `[OnlineSubsystem]`, set `DefaultPlatformService=Steam` and ensure `[OnlineSubsystemSteam] bEnabled=true`.
2. Configure Steam AppId:
   - Add `bUseSteamNetworking=true` and `SteamDevAppId=<YourAppId>` (or `480` for local testing) under `[OnlineSubsystemSteam]`.
3. Session settings compatibility:
   - `UEMRSessionSubsystem` already sets `bUsesPresence` and `bUseLobbiesIfAvailable` so Steam lobbies work without code changes. Keep `SEARCH_PRESENCE` when finding sessions.
4. Packaging/testing:
   - Include `steam_api` redistributables and launch clients with `-nosteam`/`-multiprocess` as needed when testing multiple instances locally.

## Epic Online Services (EOS)
1. Enable EOS plugins:
   - In `Moba.uproject`, enable `OnlineSubsystemEOS` and `OnlineSubsystemEOSPlus`; disable `OnlineSubsystemNull`.
   - Set `DefaultPlatformService=EOSPlus` (or `EOS`) in `Config/DefaultEngine.ini`.
2. Credentials and product settings:
   - Add `[OnlineSubsystemEOS]` keys such as `ProductId`, `SandboxId`, `DeploymentId`, `ClientId`, `ClientSecret`, and set `bUseEAS=true`/`bUseEOSConnect=true` per your desired auth flow.
3. Session/permissions:
   - Existing session settings (presence + lobbies) are compatible. For cross-platform, ensure `bAllowJoinViaPresence` and `bAllowJoinInProgress` remain true and configure permissions in the EOS Dev Portal.
4. Net driver choice:
   - Keep the IpNetDriver for peer-hosted sessions. If you migrate to P2P relay, update `NetDriverDefinitions` accordingly.

## Code impact
The gameplay layer (lobby GameMode/GameState/PlayerState/SessionSubsystem) remains unchanged because it uses `Online::GetSubsystem` and the `IOnlineSession` interface. Only configuration and plugin activation should be needed when swapping providers.
