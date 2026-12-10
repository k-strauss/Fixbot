

La navigation WinUI utilise maintenant le contrat C++ type
`src/ui/winui/NavigationSection.h`. Les identifiants de destinations sont
convertis en enum avant l'affichage du contenu ; une destination inconnue est
signalee explicitement. Cela prepare la separation entre navigation, pages et
services applicatifs.
