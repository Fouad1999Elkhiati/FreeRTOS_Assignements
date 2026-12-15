# TP1 — Deux LEDs avec vTaskDelay (FreeRTOS / STM32F103) — Simulation Renode sur Ubuntu

Projet **prêt à compiler** : noyau FreeRTOS + port Cortex-M3, code des deux tâches,
startup, linker script, Makefile et script Renode. Il se compile sans le pack CMSIS
de ST (les registres utiles sont définis dans `include/stm32f103.h`).

## Contenu

```
TP1_FreeRTOS_2LEDs/
├── src/
│   ├── main.c                 # les 2 tâches led1/led2 (corrigé : PC13 + PC14)
│   ├── FreeRTOSConfig.h       # config noyau (tick 1 ms, CPU 8 MHz)
│   └── startup_stm32f103.c    # table des vecteurs + Reset_Handler
├── include/                   # headers FreeRTOS + stm32f103.h
├── freertos/                  # tasks.c, list.c, queue.c, timers.c, port.c, heap_4.c
├── stm32f103.ld               # linker (64K flash / 20K RAM)
├── Makefile
└── bluepill.resc              # script de simulation Renode
```

## Corrections apportées au code de l'énoncé
1. `gpio_init()` ne configurait **que PC13** ; **PC14** (utilisée par `led2`) n'était
   jamais mise en sortie. C'est corrigé (bits 24..27 de `GPIOC->CRH`).
2. Ajout d'une sortie **USART1 (PA9)** dans chaque tâche pour **voir l'alternance
   dans la console** Renode (l'énoncé demande « console / GPIO »).

---

## Étape 1 — Installer la toolchain ARM

```bash
sudo apt update
sudo apt install -y gcc-arm-none-eabi make
arm-none-eabi-gcc --version   # vérifier
```

## Étape 2 — Compiler

Depuis le dossier du projet :

```bash
make
```

Produit `firmware.elf` et `firmware.bin`. `make` affiche la taille (`text/data/bss`).
`make clean` pour repartir de zéro.

## Étape 3 — Installer Renode

Le plus simple, le paquet .deb officiel (build « latest ») :

```bash
wget https://builds.renode.io/renode-latest.deb
sudo apt install -y ./renode-latest.deb
```
Alternative : télécharger le `.deb` d'une version numérotée depuis la page des
releases <https://github.com/renode/renode/releases> puis `sudo apt install -y ./<fichier>.deb`.

Vérifier : `renode --version`.

## Étape 4 — Lancer la simulation

Depuis le dossier du projet (là où se trouve `firmware.elf`) :

```bash
renode bluepill.resc
```

Une fenêtre **UART (usart1)** s'ouvre et affiche en boucle :

```
=== TP1 FreeRTOS : demarrage de l'ordonnanceur ===
LED1 (PC13) toggle  [500 ms]
     LED2 (PC14) toggle  [200 ms]
     LED2 (PC14) toggle  [200 ms]
LED1 (PC13) toggle  [500 ms]
     LED2 (PC14) toggle  [200 ms]
...
```

On observe que **LED2 apparaît ~2,5× plus souvent que LED1** (200 ms vs 500 ms) :
c'est l'ordonnanceur qui entrelace les deux boucles infinies sur un seul cœur.

### Commandes utiles dans le moniteur Renode
- `pause` / `start` : arrêter / reprendre.
- `quit` : quitter.
- Pour **voir les toggles GPIO** (registre ODR horodaté), décommente dans
  `bluepill.resc` la ligne :
  ```
  sysbus LogPeripheralAccess sysbus.gpioPortC true
  ```
- Si l'UART s'appelle autrement sur ta version de Renode, liste les périphériques :
  `peripherals` puis adapte `showAnalyzer sysbus.<nom>`.

## Étape 5 — Ce qu'il faut comprendre
`vTaskDelay(pdMS_TO_TICKS(n))` place la tâche à l'état **Blocked** et **rend le CPU**.
Pendant ce temps l'ordonnanceur exécute l'autre tâche prête. Les deux tâches ont la
**même priorité (1)** : c'est bien le blocage temporaire via `vTaskDelay` (et non la
priorité) qui produit l'alternance à deux cadences différentes.

---

## Variante : vraie carte Blue Pill (optionnel)
Après `make`, flasher via ST-Link :
```bash
sudo apt install -y stlink-tools
st-flash write firmware.bin 0x08000000
```
La LED embarquée (PC13) clignotera ; brancher une LED externe sur PC14 pour led2.

## Note
Le projet a été vérifié au niveau source (cohérence port Cortex-M3 ↔ table des
vecteurs ↔ FreeRTOSConfig). La compilation finale se fait sur ta machine à l'étape 2.
