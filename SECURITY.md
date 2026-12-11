# Audit de securite, confidentialite et code - V11

Date de revue : 2026-12-09
Depot : k-strauss/Fixbot, branche main

## Perimetre et methode

Revue statique des sources C++ et de la configuration CMake presentes dans le depot.
Aucun binaire n'a ete compile ou execute pendant cette etape. Les constats ci-dessous
ne constituent donc pas une certification de securite ni un test dynamique.

## Corrections appliquees

### Nettoyage des fichiers temporaires
- Le parcours recursif a ete retire : seuls les fichiers directement places dans
  les deux dossiers temporaires connus sont examines. Les sous-dossiers restent intacts.
- Les fichiers masques, systeme, en lecture seule et les points de reanalyse sont ignores.
- Chaque fichier candidat est ouvert avec FILE_FLAG_OPEN_REPARSE_POINT et controle
  depuis son handle avant suppression.
- La suppression est demandee sur le handle avec SetFileInformationByHandle,
  au lieu de rappeler DeleteFileW sur le chemin.
- Les resultats distinguent les fichiers ignores des erreurs d'acces.

### Desactivation et restauration du demarrage
- La desactivation compare a nouveau le type et les donnees de l'entree du Registre
  juste avant de la retirer. Si l'entree a change depuis sa sauvegarde, l'action
  est annulee.
- La restauration n'accepte plus un chemin de Registre arbitraire provenant de la
  sauvegarde : seules les deux cles Run et RunOnce autorisees sont admises.
- Le nom sauvegarde doit correspondre au nom demande.
- Les types et tailles des champs de sauvegarde sont controles, avec des limites
  sur les chaines et les donnees binaires.

### Interface
- La page « Conseils et historique » utilise maintenant la meme procedure de page
  que les autres onglets. Les messages des boutons de cette page sont transmis
  a la fenetre principale.

## Confidentialite verifiee dans les sources
- Les modules audites utilisent les API Windows locales pour les diagnostics,
  le Registre, les fichiers temporaires, l'historique et les actions de reparation.
- Aucun client HTTP, socket, telemetrie ou appel a une API distante n'a ete identifie
  dans les fichiers C++ examines.
- L'historique est conserve dans le profil Windows courant, sous
  %LOCALAPPDATA%\\FixBot\\history.log. Il n'est ni chiffre ni automatiquement
  purge et peut contenir des informations detaillees sur le PC. L'utilisateur
  doit proteger son compte Windows et peut supprimer ce fichier manuellement.
- Les permissions du journal reposent sur celles heritees du dossier du profil ;
  aucune ACL specifique n'est configuree par FixBot.

## Risques et limites restant a traiter
- Vider la Corbeille est une action irreversible depuis l'interface FixBot et
  doit etre utilisee avec prudence.
- Le nettoyage temporaire est maintenant volontairement limite aux fichiers
  directement dans les dossiers racine connus ; il ne nettoie plus les sous-dossiers.
- L'analyse est executee sur le thread de l'interface et peut rendre la fenetre
  temporairement non reactive sur un PC lent. A traiter lors de l'audit complet.
- L'historique n'a pas de rotation automatique ; le lecteur refuse les journaux
  superieurs a 8 Mio, mais l'ecriture peut continuer a augmenter leur taille.
- Les resultats de diagnostic peuvent contenir des noms de processus, chemins,
  noms d'entrees de demarrage et informations de peripheriques.
- Cette revue statique ne remplace pas l'analyse dynamique, les tests de permissions,
  ni les tests sur Windows 10 et Windows 11.

## Audit complet du code - V11

La revue statique a egalement couvert les scanners RAM, demarrage, pilotes et fichiers temporaires,
le moteur de conseils, l'historique, les fonctions de reparation, l'interface Win32 et CMake.

Corrections complementaires appliquees :
- Le scanner de demarrage borne les tailles des valeurs du Registre, verifie leur alignement UTF-16 et exige un terminateur nul avant de construire une chaine.
- Le scanner de pilotes controle les types, tailles, alignements et terminateurs des proprietes SetupAPI et des chaines lues dans le Registre.
- La recherche d'une entree a desactiver borne aussi la taille de sa sauvegarde et valide les donnees relues avant de permettre la modification du Registre.

Points restant a verifier ou ameliorer :
- La fenetre effectue encore les analyses et certaines reparations sur son thread principal ; elle peut sembler bloquee pendant une operation longue.
- Plusieurs creations de controles Win32 ne verifient pas individuellement leur retour.
- Certains parcours de fichiers ne rapportent pas toutes les erreurs renvoyees par FindNextFileW ; les compteurs d'acces peuvent donc etre incomplets.
- Le scanner temporaire est en lecture seule, mais son parcours par chemins n'est pas protege contre tous les changements de dossiers concurrents pendant le scan.
- Le journal local n'a toujours pas de rotation automatique ni de synchronisation multi-instance.
- La desactivation du demarrage est limitee au profil actuel et aux valeurs Run/RunOnce.
- Les performances, les droits necessaires et le comportement des API doivent etre confirmes par des tests sur de vraies machines Windows 10 et 11.

## Conclusion V11

Les corrections ci-dessus reduisent plusieurs risques identifies dans les actions
de nettoyage et de restauration du Registre. FixBot reste un logiciel en cours de
developpement : ne pas considerer cette revue comme une garantie d'absence de faille.
La compilation et les tests restent reportes a la phase finale.

La V11 ne constitue pas une validation de fonctionnement : aucun compilateur n'a ete lance,
aucun executable n'a ete produit et aucun test dynamique n'a ete execute. La phase finale
doit inclure compilation, tests Windows 10/11 et corrections basees sur les resultats.

## Phase finale - limites de validation

Un workflow GitHub Actions compile maintenant la configuration Release x64 avec MSVC
sur un runner Windows et archive le fichier FixBot.exe. Un build vert prouvera que le
projet se compile dans cet environnement, mais pas que toutes les fonctions se comportent
correctement sur Windows 10/11. Aucun test UI interactif, aucune verification sur un poste
Windows 10 et aucune verification sur un poste Windows 11 ne sont automatisees a ce stade.
L'artefact est temporaire (14 jours) et ne doit pas etre considere comme une version publiee
tant que les tests pratiques ne sont pas termines.


## Resultat de la premiere compilation automatisee

La configuration CMake/MSVC sur un runner Windows Server 2025 a reussi. La compilation a
echoue sur des acces incorrects aux membres FILETIME dans TempScanner.cpp et Repair.cpp ;
les membres ont ete remplaces par dwLowDateTime et dwHighDateTime. Le controle a aussi releve
des definitions UNICODE redondantes dans main.cpp, depuis retirees.

Cette premiere execution n'a pas produit d'executable. Les corrections sont poussees sur main,
mais elles ne sont pas encore confirmees par une nouvelle compilation. Le runner utilise Windows
Server 2025 : ce resultat ne remplace pas des tests sur Windows 10 et Windows 11 de bureau.


## Deuxieme compilation automatisee - reussite

Apres correction des erreurs FILETIME, le run GitHub Actions #8 a termine avec le statut
success. CMake configure, MSVC compile la cible Release x64, le controle du fichier executable
passe et l'artefact est publie. Le journal MSBuild indique zero avertissement et zero erreur.
Le fichier produit est `FixBot.exe` (389 632 octets), embarque seul dans l'artefact ZIP.

Le runner etait Windows Server 2025. Ce resultat valide la compilation, pas les essais
fonctionnels sur Windows 10/11. L'interface, les actions de reparation et les comportements
selon les permissions doivent encore etre testes sur ces versions de Windows.


## Etape 10 - durcissement complementaire et compatibilite

Date de revue : 2026-12-11

### Corrections appliquees a l'historique local

- La taille maximale du journal est maintenant bornee a 8 Mio aussi lors de l'ecriture. Si une nouvelle entree depasserait cette limite, l'ecriture est refusee et l'appelant recoit un echec ; les anciennes entrees ne sont pas effacees automatiquement.
- Le lecteur et l'ecrivain ouvrent le fichier avec `FILE_FLAG_OPEN_REPARSE_POINT` et refusent les objets qui sont des repertoires ou des points de reanalyse.
- Le dossier `FixBot` sous `%LOCALAPPDATA%` est refuse s'il est lui-meme un point de reanalyse.
- Le lecteur conserve sa limite de 8 Mio et ses controles de taille/alignement UTF-16.

### Revue statique de compatibilite

- Le projet WinUI cible le SDK Windows 10.0.26100.0 et declare une version minimale 10.0.19041.0 (Windows 10 version 2004). Cela exprime la cible de compilation et le minimum declare ; ce n'est pas une preuve d'execution sur chaque edition de Windows.
- Le projet reste x64 et utilise MSVC v143, C++17 et Windows App SDK 2.7.0.
- Les operations de diagnostic et de reparation WinUI passent par des threads de travail ; l'annulation des diagnostics reste cooperative entre les etapes et ne peut pas interrompre un scanner au milieu d'un appel.
- Les actions de reparation conservent leurs confirmations et leurs limites fonctionnelles documentees.

### Limites restant ouvertes avant livraison

- Cette etape est une revue statique des sources et configurations ; aucun build, test automatise, test de permissions ou test sur machine Windows 10/11 n'a ete lance.
- Le parcours du scanner temporaire reste expose a certains changements concurrents de repertoires pendant l'analyse ; les erreurs de `FindNextFileW` ne sont pas toutes comptabilisees.
- Le journal n'a pas de rotation automatique ni de synchronisation multi-instance. Une fois la limite atteinte, les nouveaux evenements ne sont plus sauvegardes tant que l'utilisateur n'a pas gere le fichier local.
- La desactivation du demarrage reste limitee aux cles Run/RunOnce du profil courant.
- Vider la Corbeille reste une action irreversible apres confirmation.
- Les pages et le comportement de theme/accessibilite doivent etre verifies sur de vraies machines et avec clavier/lecteur d'ecran.

Cette revue ne constitue ni une certification de securite ni une garantie de compatibilite. Les validations dynamiques sont reservees a la phase finale.
