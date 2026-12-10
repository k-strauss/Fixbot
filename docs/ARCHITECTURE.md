

## Politique de validation pendant les phases

Les compilations automatiques sont desactivees pendant la construction des
phases. Le workflow Windows est declenche manuellement uniquement afin de
reserver la compilation complete Win32 + WinUI 3 a la phase finale. Les erreurs
relevees lors de l'essai WinUI precedent doivent etre corrigees dans le code
avant cette compilation finale. Aucun resultat de compilation n'est revendique
pour les modifications suivantes tant que cette validation n'a pas eu lieu.
