# Audit de securite et de confidentialite - V10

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

## Conclusion V10

Les corrections ci-dessus reduisent plusieurs risques identifies dans les actions
de nettoyage et de restauration du Registre. FixBot reste un logiciel en cours de
developpement : ne pas considerer cette revue comme une garantie d'absence de faille.
La compilation et les tests restent reportes a la phase finale.
