# b42ui

L'afficheur en direct des testeurs `b42` : un tableau de bord dans le terminal, avec un panneau « debugger ». Un seul fichier C, sans dependance.

```sh
make                 # cc -std=c99 -Wall -Wextra -O2 -o b42ui b42ui.c
```

`b42` le compile tout seul au `b42 update` (dans `~/.b42/bin`) et le lance quand la sortie est un terminal. Sans `cc`, ou avec `b42 --plain`, c'est l'affichage classique.

## Ce qu'il montre

- **A gauche** : les verifications du sujet, la grille des fonctions (libft, printf) ou la matrice test x BUFFER_SIZE (gnl), la progression, l'echec force en cours (`malloc`, `read`...) et les KO.
- **A droite, le debugger** : l'unite suivie (ou celle que tu choisis), le vrai source du test avec la ligne courante, ce qui est compare (differences surlignees caractere par caractere), et au KO l'onglet **ta fonction** : ta ligne fautive pour une erreur memoire, ou les lignes executees par l'appel fautif (`x3`) et celles jamais atteintes (`░`) pour une mauvaise valeur.

## Touches

| Touche | Effet |
|---|---|
| `←↑↓→` ou `hjkl` | choisir une unite |
| `c` ou `Tab` | basculer entre le test et ta fonction |
| `PgUp` `PgDn` (ou `[` `]`) | faire defiler le code |
| `r` | relancer l'unite choisie (ou suivie) |
| `w` | mode watch : relance quand un fichier de ton projet change |
| `Entree` | terminal etroit : afficher le debugger a la place de la grille |
| `Echap` | revenir au suivi automatique |
| `p` | pause |
| `q` | quitter |

## Modes

```sh
b42ui --follow EVENTS [--rerun 'CMD']    # en direct (c'est ce que lance b42)
b42ui --replay EVENTS [--size 120x36] [--select NOM] [--view 0|1]   # une image de l'etat final, sans terminal
b42ui --demo --project ~/libft ../libft/tests                       # evenements fabriques, KO mis en scene
```

`--rerun` : commande lancee avec le nom de l'unite en argument et `B42_EVENTS` pointant vers un nouveau fichier (le testeur le remplit comme d'habitude).

## Evenements

Les testeurs ecrivent un fichier d'evenements quand `B42_EVENTS` est defini : [PROTOCOL.md](PROTOCOL.md). `python3 check_events.py build/events.log` le valide.
