# Protocole d'evenements de b42ui (v1)

Les testeurs (`libft/`, `gnl/`, `printf/`) ecrivent des evenements, `b42ui` les affiche en direct. Un testeur qui ne
definit pas `B42_EVENTS` se comporte exactement comme avant (sortie texte identique, octet pour octet).

## Transport

- `B42_EVENTS=<fichier>` : le fichier d'evenements (il est cree/vide au lancement du testeur : `: > "$B42_EVENTS"`).
- **Plusieurs processus y ecrivent en meme temps** (`run_tests.sh`, chaque programme de test) : ouvrir en
  `O_WRONLY|O_APPEND|O_CREAT` et faire **un seul `write()` par ligne**, ligne complete (`...\n`) de 1000 octets au plus.
  En shell : `printf '...\n' >>"$B42_EVENTS"` (une seule commande `printf` par ligne).
- Une ligne = un evenement, champs separes par une **tabulation**. Dans un champ, remplacer tabulation, retour chariot
  et saut de ligne par une espace, et tronquer a 160 octets (jamais au milieu d'un caractere UTF-8).
- Les chaines (obtenu, attendu, expression) sont ecrites **echappees a la C** : `\n`, `\t`, `\\`, `\"`, `\xNN` pour le
  reste des octets non imprimables. Sans guillemets autour.
- Les chemins de fichiers sont relatifs : `file` (le test) au dossier du testeur, `ufile` (ton code) au dossier du projet.

## Evenements

| Evenement | Champs apres le nom | Emis par | Sens |
|---|---|---|---|
| `hello` | `projet` `dossier_affiche` `sanitizers` `dossier_projet` `dossier_testeur` | run_tests.sh | une fois, en premier. `projet` = `libft` / `gnl` / `printf` |
| `group` | `nom` | run_tests.sh | titre d'un groupe (les `fn` suivants lui appartiennent) |
| `fn` | `nom` | run_tests.sh | declare une unite, dans l'ordre d'affichage |
| `layout` | `grid` ou `matrix` puis les colonnes | run_tests.sh | `matrix` : les noms `fn` sont `ligne@colonne` (gnl : `test@BUFFER_SIZE`) |. `layout` peut arriver avant ou apres les `fn` (l'afficheur reconstruit la matrice). Les `check` recus apres un `ko` ne changent pas le detail du KO
| `phase` | `texte` | run_tests.sh | etape en cours (« compilation de ta libft »...) |
| `pre` | `ok` ou `ko` puis `texte` | run_tests.sh | verifications avant les tests (fichiers, header, Makefile, depot) |
| `start` | `nom` | test_one.sh | l'unite commence |
| `check` | `nom` `n` `total` `file` `line` `expr` `obtenu` `attendu` `vars` | programme de test | verification en cours. `n` = numero (1, 2, ...), `total` = 0 si inconnu. **Limite : au plus un evenement par 40 ms et par processus** (le premier et le dernier toujours) |
| `inject` | `nom` `kind` `k` `total` | programme de test | echec force : `kind` = `malloc` / `read` / `write`, k-ieme appel sur `total` (0 si inconnu) |
| `fin` | `nom` `code` `n` | test_one.sh | le programme de test s'est termine : `code` = code retour (0 ok, 1 verification KO, 42 sanitizer, 124 timeout, 134/139 crash), `n` = nombre de verifications |
| `ok` | `nom` `n` | run_tests.sh (affichage final) | resultat definitif OK |
| `ko` | `nom` `file` `line` `expr` `obtenu` `attendu` `kind` `ufile` `uline` `aline` `msg` | programme de test (valeur) ou run_tests.sh (autres) | resultat KO. `kind` : `value` (mauvaise valeur), `sanitizer`, `crash`, `timeout`, `compile`, `file` (nom, prototype, header, Makefile). `ufile`/`uline` : la ligne de TON code en cause (0 si inconnue), `aline` : ligne ou le bloc fautif a ete alloue (0 si inconnue), toujours dans le meme fichier que `ufile` (0 sinon). `msg` : `titre\|explication` (une seule barre verticale) |
| `cov` | `nom` `ufile` `spec` | run_tests.sh | couverture de l'appel fautif : `spec` = `ligne=compteur,ligne=compteur` (compteur 0 = jamais executee) |
| `skip` | `nom` `raison` | run_tests.sh | pas encore codee / pas testable |
| `done` | `ok` `ko` `skip` | run_tests.sh | fin de la verification |

Champs optionnels vides : mettre `-` pour une chaine, `0` pour un nombre. Un evenement d'unite (`start`, `check`,
`inject`, `fin`, `ok`, `ko`, `cov`, `skip`) n'est valable que si l'unite a ete declaree par `fn`.

Le dernier `ok` / `ko` / `skip` d'une unite fait foi : `fin` est provisoire (il permet d'afficher le resultat tout de
suite, avant la mise en forme finale).

## Verifier

```sh
python3 ui/check_events.py build/events.log      # validation + resume (exit 1 si invalide)
```

Exemples de lignes (tabulations remplacees par ` | ` ici) :

```text
hello | libft | ~/libft | address,undefined | /home/me/libft | /home/me/b42_testers/libft
group | libc
fn | isalpha
start | isalpha
check | isalpha | 130 | 0 | tests/test_ft_isalpha.c | 11 | ft_isalpha(c) | 1 | 1 | c = 129
fin | isalpha | 0 | 257
ok | isalpha | 257
ko | substr | tests/test_ft_substr.c | 14 | ft_substr("hello world", 6, 100) | hel | world | value | - | 0 | 0 | -
ko | strjoin | tests/test_ft_strjoin.c | 13 | ft_strjoin("", "abc") | - | - | sanitizer | ft_strjoin.c | 33 | 29 | AddressSanitizer : heap-buffer-overflow|ecriture de 1 octet apres la fin du bloc
cov | substr | ft_substr.c | 22=1,24=1,27=1,28=1,30=1,31=1,33=0
done | 40 | 2 | 1
```
