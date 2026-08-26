<?php

namespace echidna\cmd;

use echidna\EchidnaPlugin;
use pocketmine\command\Command;
use pocketmine\command\CommandSender;
use pocketmine\permission\DefaultPermissions;
use pocketmine\utils\TextFormat;

class EchidnaCommand extends Command  {

    public function __construct(
        private EchidnaPlugin $plugin
    )
    {
        parent::__construct("echidna", "The Echidna-Interface command", "/echidna help", ["ac"]);
        $this->setPermission(DefaultPermissions::ROOT_USER);
    }

    public function execute(CommandSender $sender, string $commandLabel, array $args): void {
        $sub = strtolower($args[0] ?? "help");

        switch ($sub) {
            case "list":
                $sessions = $this->plugin->getSessionManager()->getAllSessions();
                $count = count($sessions);
                $sender->sendMessage("§6--- §eEchidna Active Sessions (§a{$count}§e) §6---");
                foreach ($sessions as $session) {
                    $sender->sendMessage(
                        "§f- §a{$session->getPlayer()} | PID: §e{$session->getMinecraftPid()} §7| Flags: §c{$session->getViolationCount()}"
                    );
                }
                return;

            case "info":
                if(!$sender->hasPermission(DefaultPermissions::ROOT_OPERATOR)) {
                    $sender->sendMessage(TextFormat::RED . "You do not have permission to use this command.");
                    return;
                }

                $targetName = $args[1] ?? "";
                if ($targetName === "") {
                    $sender->sendMessage("§cUsage: /echidna info <player>");
                    return;
                }

                $session = $this->plugin->getSessionManager()->getSessionByPlayer($targetName);
                if ($session === null) {
                    $sender->sendMessage("§cNo active anticheat session found for '{$targetName}'.");
                    return;
                }

                $sender->sendMessage("§6--- §eEchidna Session Info: §f{$session->getPlayer()} §6---");
                $sender->sendMessage("§eEndpoint: §f" . $session->getAddress()->toString());
                $sender->sendMessage("§eClient Version: §f" . $session->getClientVersion());
                $sender->sendMessage("§eOS Info: §f" . $session->getOsInfo());
                $sender->sendMessage("§eMinecraft PID: §f" . $session->getMinecraftPid());
                $sender->sendMessage("§eHardware ID: §f" . $session->getHardwareId());
                $sender->sendMessage("§eViolation Flags: §c" . $session->getViolationCount());

                foreach ($session->getViolations() as $i => $v) {
                    $size = $v->fileSize > 0 ? " ($v->fileSize bytes)" : "";
                    $sender->sendMessage("  §7#" . ($i + 1) . " §c[$v->flagCode}] §f$v->details$size");
                }
                return;

            case "killp":
                if(!$sender->hasPermission(DefaultPermissions::ROOT_OPERATOR)) {
                    $sender->sendMessage(TextFormat::RED . "You do not have permission to use this command.");
                    return;
                }

                $targetName = $args[1] ?? "";
                if ($targetName === "") {
                    $sender->sendMessage("§cUsage: /echidna kill <player>");
                    return;
                }

                $session = $this->plugin->getSessionManager()->getSessionByPlayer($targetName);
                if ($session === null) {
                    $sender->sendMessage("§cNo active anticheat session found for '$targetName'.");
                    return;
                }

                $session->terminateProcess();
                $sender->sendMessage("§aSent terminate order to client '$targetName'. Minecraft will close.");
                return;
            default:
                $sender->sendMessage("§6--- §eEchidna Anticheat Commands §6---");
                $sender->sendMessage("§e/echidna list §7- List all connected anticheat clients");
                $sender->sendMessage("§e/echidna info <player> §7- View player anticheat info & flags");
                $sender->sendMessage("§e/echidna killp <player> §7- Kill player's Minecraft process");
        }
    }
}