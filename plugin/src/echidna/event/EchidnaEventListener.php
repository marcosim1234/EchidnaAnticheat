<?php

declare(strict_types=1);

namespace echidna\event;

use echidna\EchidnaPlugin;
use pocketmine\event\Listener;
use pocketmine\event\player\PlayerJoinEvent;
use pocketmine\permission\DefaultPermissions;
use pocketmine\scheduler\ClosureTask;

final class EchidnaEventListener implements Listener {

    public function __construct(
        private EchidnaPlugin $plugin
    ) {}

    public function onViolation(EchidnaViolationEvent $event): void {
        $session = $event->getSession();
        $violation = $event->getViolation();
        $player = $session->getPlayer();
        $flagCode = $violation->flagCode;
        $details = $violation->details;

        $this->plugin->getLogger()->warning(
            "§c[Echidna] Violation detected for §f{$player}§c: [§e{$flagCode}§c] §f{$details}"
        );

        $broadcast = (bool) $this->plugin->getConfig()->get("broadcast_alerts", true);
        if ($broadcast) {
            foreach ($this->plugin->getServer()->getOnlinePlayers() as $onlinePlayer) {
                if ($onlinePlayer->hasPermission("echidna.alerts") || $onlinePlayer->hasPermission(DefaultPermissions::ROOT_OPERATOR)) {
                    $onlinePlayer->sendMessage("§c[Echidna] §e{$player} §cflagged §e[{$flagCode}] §f{$details}");
                }
            }
        }

        $autoKill = (bool) $this->plugin->getConfig()->get("auto_kill_on_cheat", true);
        if ($autoKill) {
            $session->terminateProcess();
        }

        $autoKick = (bool) $this->plugin->getConfig()->get("auto_kick_on_cheat", true);
        if ($autoKick) {
            $onlinePlayer = $this->plugin->getServer()->getPlayerExact($player);
            if ($onlinePlayer !== null && $onlinePlayer->isConnected()) {
                $onlinePlayer->kick("§c[Echidna Anticheat] Cheat detected: [{$flagCode}]");
            }
        }
    }

    public function onPlayerJoin(PlayerJoinEvent $event): void {
        $requireAnticheat = (bool) $this->plugin->getConfig()->get("require_anticheat", false);
        if (!$requireAnticheat) {
            return;
        }

        $player = $event->getPlayer();
        $playerName = $player->getName();
        $gracePeriod = (int) $this->plugin->getConfig()->get("connect_grace_period", 5);

        $this->plugin->getScheduler()->scheduleDelayedTask(new ClosureTask(function () use ($playerName): void {
            $onlinePlayer = $this->plugin->getServer()->getPlayerExact($playerName);
            if ($onlinePlayer === null || !$onlinePlayer->isConnected()) {
                return;
            }

            $session = $this->plugin->getSessionManager()->getSessionByPlayer($playerName);
            if ($session === null) {
                $onlinePlayer->kick("§cEchidna Anticheat is required to play on this server.");
            }
        }), max(1, $gracePeriod * 20));
    }
}
