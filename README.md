# FixBot

FixBot est un assistant Windows en C++ qui aide les utilisateurs a comprendre
les problemes de leur ordinateur et, a terme, a effectuer des reparations
locales avec leur accord.

## Objectifs du projet

- Analyser l'espace disque.
- Analyser l'utilisation de la memoire RAM.
- Identifier les programmes lances au demarrage de Windows.
- Examiner les pilotes installes.
- Rechercher les fichiers temporaires pouvant etre nettoyes sans risque.
- Proposer des reparations controlees par l'utilisateur.
- Expliquer les resultats en francais simple.
- Conserver un historique local des operations.

## Technologies

- C++17
- API Win32
- CMake

## Compatibilite visee

- Windows 10
- Windows 11

## Confidentialite

FixBot est concu pour fonctionner localement. Le projet ne doit pas envoyer
de donnees personnelles vers un serveur et les fonctions principales doivent
rester utilisables sans connexion Internet.

## Etat du projet

### Version 1 - Premiere interface et scan de base

- Fenetre Windows native.
- Bouton « Scanner mon PC ».
- Lecture de l'espace total, utilise et libre du disque qui contient Windows.
- Lecture de la RAM totale, utilisee et disponible.
- Messages simples en francais selon le niveau d'occupation.

Cette version est une premiere base de developpement. Elle n'a pas encore ete
compilee ni testee sur Windows.

## Compilation

La compilation sera faite uniquement lorsque les fonctionnalites prevues
seront implementees et que le depot sera pret pour la phase finale.
