# garlic_launcher — payload GoldHEN pour lancer Garlic LLM

Petit payload `.bin` pour le BinLoader de GoldHEN (port 9090, PS4 fat FW 11.00).
Au lancement : charge libSceSystemService, résout `sceLncUtilLaunchApp`, récupère
l'utilisateur connecté, puis lance Garlic LLM (Title ID `PSAI00001`) et se termine.

Non testé sur PS4 : à valider avec `test_lanceur.py --loader aucun`, en Ethernet.

## Construire le .bin (2 façons, aucune ne nécessite de toolchain local)

### A. GitHub Actions (recommandé)
1. Crée un dépôt privé (ex. `ps4-garlic-launcher`) et pousse-y le contenu de ce dossier.
2. L'onglet **Actions** lance le build tout seul. Télécharge l'artefact
   `garlic_launcher-bin` : il contient `garlic_launcher.bin`.

### B. En local avec Docker
```
git clone https://github.com/Scene-Collective/ps4-payload-sdk
docker build -t ps4sdk -f ps4-payload-sdk/Dockerfile ps4-payload-sdk
docker run --rm -v "$PWD":/app -w /app -e PS4SDK=/lib/ps4-payload-sdk ps4sdk make
# -> garlic_launcher.bin
```

## Tester
PS4 en Ethernet (sur la box), Garlic fermé :
```
python test_lanceur.py --ip <IP_PS4> --loader aucun --elf garlic_launcher.bin
```
(`--loader aucun` envoie le .bin directement au BinLoader 9090.)
Attendu : notification « Garlic launcher: PSAI00001 lance », puis Garlic s'ouvre.
