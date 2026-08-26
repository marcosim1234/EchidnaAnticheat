<?php

declare(strict_types=1);

namespace echidna;

use echidna\cmd\EchidnaCommand;
use echidna\enum\DisconnectReason;
use echidna\event\EchidnaEventListener;
use echidna\network\EchidnaNetworkInterface;
use echidna\session\EchidnaSessionManager;
use pocketmine\command\Command;
use pocketmine\command\CommandSender;
use pocketmine\plugin\PluginBase;
use pocketmine\scheduler\ClosureTask;

class EchidnaPlugin extends PluginBase {

    private EchidnaNetworkInterface $networkInterface;
    private EchidnaSessionManager $sessionManager;


    protected function onEnable(): void {
        $this->saveDefaultConfig();

        $bindIp = (string) $this->getConfig()->get("bind_ip", "0.0.0.0");
        $port = (int) $this->getConfig()->get("port", 19133);

        $this->networkInterface = new EchidnaNetworkInterface($this, $this->getServer()->getTickSleeper(), $bindIp, $port);
        $this->sessionManager = new EchidnaSessionManager($this, $this->networkInterface);

        $this->getServer()->getNetwork()->registerInterface($this->networkInterface);
        //$this->getServer()->getPluginManager()->registerEvents(new EchidnaEventListener($this), $this);

        $this->getServer()->getCommandMap()->register("echidna", new EchidnaCommand($this));

        $timeoutSec = (float) $this->getConfig()->get("session_timeout", 15.0);

        $this->getScheduler()->scheduleRepeatingTask(new ClosureTask(function () use ($timeoutSec): void {
            $this->sessionManager->checkTimeouts($timeoutSec);
        }), 20);

        $this->getLogger()->info("Echidna interface loaded.");
    }

    protected function onDisable(): void {
        if (isset($this->sessionManager)) {
            foreach ($this->sessionManager->getAllSessions() as $session) {
                $session->disconnect(DisconnectReason::SERVER_TERMINATE);
            }
        }
    }


    public function getSessionManager(): EchidnaSessionManager {
        return $this->sessionManager;
    }
}
