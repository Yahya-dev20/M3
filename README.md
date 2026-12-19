# Mini-projet n°3 — Simulateur M/M/1, M/M/c et M/M/1/K

**Pour comprendre le projet, commence par [les fichiers à étudier en priorité](#priorites).** Pour le tester, ouvre `simulateur.exe`. Le [cahier des charges initial](#cahier-des-charges-initial) reste disponible en fin de document.

<a id="priorites"></a>
## Sur quels fichiers se concentrer ?

Si tu n’as que 30 minutes, passe 5 minutes sur les structures, 15 sur la boucle de simulation, puis 10 sur le générateur et les formules. Vérifie ensuite que tu sais refaire [l’exemple à trois clients](#exemple) à la main.

| Ordre | Fichier à ouvrir | Question à laquelle tu dois savoir répondre |
|---|---|---|
| 1 | [include/simulation.h](include/simulation.h) | Quelles données entrent dans le simulateur et quels résultats en sortent ? |
| 2 | [src/simulation.c](src/simulation.c) | Comment le programme choisit-il le prochain événement, fait-il attendre un client et mesure-t-il les performances ? |
| 3 | [src/exponentielle.c](src/exponentielle.c) | Comment un taux de 10 clients/s devient-il une durée aléatoire ? |
| 4 | [src/theorie.c](src/theorie.c) | Comment prévoir les résultats sans simuler les clients ? |
| 5 | [tests/tests.c](tests/tests.c) et [src/main.c](src/main.c) | Comment vérifier le moteur et reproduire les expériences du rapport ? |
| 6 | [interface/filelab.c](interface/filelab.c) | Que se passe-t-il quand on appuie sur Entrée ou qu’on clique sur un bouton ? |

**Le fichier central est `src/simulation.c`.** Pour une soutenance sur les files d’attente, concentre-toi sur `simuler_trace()`. Pour une démonstration de l’interface, suis plutôt `activate()`, `run()` et `paint()` dans `interface/filelab.c`. Tu peux laisser les détails du dessin et de l’icône pour la fin.

### Du bouton au résultat

Le projet contient deux programmes qui utilisent le même moteur. C’est pourquoi le bouton graphique fonctionne sans passer par le menu du terminal.

```text
Fenêtre Windows                            Terminal ou études automatiques
interface/filelab.c                        src/main.c
wWinMain → proc → activate → run           main → [experiences] → calcul
             │                                           │
             │                               simuler (sans graphique)
             └───────────────────┬───────────────────────┘
                                 ↓
                   src/simulation.c → simuler_trace
                                 │
                                 ├── exponentielle → durées aléatoires
                                 └── Bilan → mesures expérimentales

Même configuration → src/theorie.c → theorie → valeurs de référence
Mesures + références → comparaison à l’écran ou dans les CSV
```

Deux sortes d’événements interviennent. **Windows** signale un clic ou une touche. **Le moteur** traite ensuite des arrivées et des départs sur une horloge virtuelle. Une simulation de plusieurs heures virtuelles peut donc finir en quelques secondes.

## Comprendre les fichiers C

### 1. Les fichiers d’en-tête dans `include/`

Un fichier `.h` décrit ce que les autres fichiers peuvent utiliser. Le fichier `.c` correspondant contient les instructions qui réalisent le travail. Une déclaration partagée évite de recopier les types et les signatures dans chaque programme.

| Fichier | Contenu et utilité |
|---|---|
| [simulation.h](include/simulation.h) | Définit les trois modèles, les structures ci-dessous et les fonctions de validation et de simulation. L’interface, les tests et le terminal utilisent ainsi les mêmes données. |
| [exponentielle.h](include/exponentielle.h) | Déclare `exponentielle(taux, etat)`. Le pointeur `etat` permet de faire avancer le générateur à chaque tirage. |
| [theorie.h](include/theorie.h) | Déclare `Mesures theorie(Config p)` et inclut `simulation.h`. Le calcul théorique renvoie les mêmes cinq indicateurs que le moteur, ce qui simplifie leur comparaison. |

Dans `simulation.h`, repère ces quatre structures avant de lire la boucle.

| Structure | Ce qu’elle représente | Exemple ou repère |
|---|---|---|
| `Config` | Les réglages de départ | `{MM1, 8, 10, 1, 0, 100000, 3101}` correspond au modèle, à λ, μ, c, K, N et à la graine, dans cet ordre. |
| `Mesures` | Les cinq indicateurs | `x` = population, `s` = séjour, `w` = attente, `pb` = blocage, `utilisation` = fraction du temps occupé par serveur. |
| `Bilan` | Le résultat complet d’un essai | `valeurs` contient les mesures. `servis` et `refuses` comptent les clients. `observation` et `fin` indiquent la dernière arrivée et le dernier départ. |
| `Trace` | Les données du graphique à l’écran | `date[i]` termine un intervalle pendant lequel la population valait `population[i]`. La limite `NB_POINTS` vaut 240. |

### 2. Le moteur dans [src/simulation.c](src/simulation.c)

`valide()` contrôle les paramètres. Pour une file infinie, il faut que les serveurs puissent traiter en moyenne plus de clients qu’il n’en arrive, donc λ < cμ. Pour M/M/1/K, les refus limitent la population à K même en surcharge. Dans le code, `k = 0` signifie que la capacité est infinie.

`simuler(p, &b)` appelle `simuler_trace(p, &b, NULL)`. Le dernier argument indique que le terminal n’a pas besoin de la courbe. L’interface fournit au contraire une adresse de type `Trace *`. Dans les deux cas, la fonction écrit le bilan à l’adresse `&b` et renvoie 1 en cas de succès ou 0 en cas d’échec.

**Suis un tour de la boucle `while (entrees < p.n || actifs)`.**

1. **Chercher le prochain événement.** `arrivee` est la prochaine date d’arrivée. Le tableau `fins` contient les dates de fin des services en cours. Le moteur choisit la date la plus proche et donne priorité au départ en cas d’égalité.
2. **Mesurer avant de changer l’état.** Pendant `date - t`, personne n’est entré ou sorti. La population était donc `actifs + file.taille`. Le moteur multiplie cette population et le nombre de serveurs occupés par la durée écoulée, puis avance `t`.
3. **Traiter une arrivée.** Si les K places sont occupées, le compteur `refuses` augmente. Sinon, un serveur libre commence le service ou `ajouter()` mémorise la date d’arrivée en fin de file.
4. **Traiter un départ.** Le moteur incrémente `servis` et libère un serveur. Si quelqu’un attend, `retirer()` récupère la date du plus ancien client. Son attente vaut `t - date_arrivee`.
5. **Démarrer le service si nécessaire.** Une durée est tirée avec μ. La prochaine fin de service est fixée à `t + duree`. Ce traitement est commun à l’admission immédiate et à la sortie de file.
6. **Terminer après N arrivées.** Le moteur met `arrivee` à l’infini et arrête de cumuler les aires. Les départs continuent jusqu’au dernier client admis. La partie après la dernière arrivée s’appelle le *vidage*.

**Pourquoi une file circulaire ?** `tete` désigne le premier client et `taille` le nombre de clients en attente. Le modulo permet de réutiliser les places libérées sans décaler le tableau. Quand il est plein, `ajouter()` double sa capacité en conservant l’ordre FIFO. La mémoire dépend surtout de la plus longue file rencontrée et du nombre de serveurs. Il suffit de stocker les dates des clients en attente, les fins de service et une courte trace.

<a id="exemple"></a>
### Exemple à refaire à la main

Prenons M/M/1/K avec K = 2 et N = 3. Pour isoler le fonctionnement de la boucle, supposons que les tirages aient donné les dates suivantes, en secondes.

| Date | Événement | En service après l’événement | En attente | Refus cumulés |
|---:|---|---|---|---:|
| 0 | Départ à vide | — | — | 0 |
| 1 | A arrive, son service dure 3 s | A | — | 0 |
| 2 | B arrive | A | B | 0 |
| 3 | C arrive, les deux places sont prises | A | B | 1 |
| 4 | A sort, B commence un service de 2 s | B | — | 1 |
| 6 | B sort | — | — | 1 |

La dernière arrivée est à **3 s**, même si C est refusé. Le dernier départ est à **6 s**. Cette distinction explique les deux dates du bilan.

| Indicateur | Calcul dans cet exemple | Résultat |
|---|---|---:|
| Population moyenne E[X] | De 0 à 3 s, la population vaut successivement 0, 1 et 2 pendant une seconde chacune. L’aire vaut 3 clients·s. | 3 / 3 = **1 client** |
| Utilisation | Le serveur travaille de 1 à 3 s dans la fenêtre observée. | 2 / 3 = **66,67 %** |
| Blocage PB | C est le seul refus sur trois arrivées. | 1 / 3 = **33,33 %** |
| Attente E[W] | A attend 0 s et B attend de 2 à 4 s. | (0 + 2) / 2 = **1 s** |
| Séjour E[S] | A reste de 1 à 4 s et B de 2 à 6 s. | (3 + 4) / 2 = **3,5 s** |

Vérifie que `servis + refuses = N`. Le client refusé contribue au blocage. Seuls A et B entrent dans les moyennes d’attente et de séjour.

### 3. Les tirages dans [src/exponentielle.c](src/exponentielle.c)

Un taux de 10 clients/s signifie que la durée moyenne entre deux événements de ce type est de 0,1 s. Les durées individuelles varient. La fonction `exponentielle()` procède en trois étapes.

1. SplitMix64 met à jour un entier de 64 bits à partir de la graine. Une même graine et les mêmes paramètres permettent de rejouer l’essai.
2. Le programme utilise 52 bits et ajoute un demi-pas pour obtenir un nombre uniforme U strictement entre 0 et 1. Cela évite `log(0)` et une durée nulle.
3. Il calcule `-log(U) / taux`. Pour U = 0,5 et μ = 10/s, le service dure environ 0,0693 s. Le moteur passe λ pour les intervalles entre arrivées et μ pour les services.

Pour présenter ce fichier, retiens surtout la dernière ligne, le rôle de la graine et la différence entre un taux et une durée. Les constantes hexadécimales servent au mélange des bits.

### 4. Les références dans [src/theorie.c](src/theorie.c)

`theorie()` calcule les moyennes attendues en régime stationnaire à partir des paramètres. Elle ne lit ni les tirages ni les mesures du moteur. On peut donc utiliser ses résultats comme référence indépendante.

| Modèle | Où regarder | Pourquoi ce calcul ? |
|---|---|---|
| M/M/1 | Branche `p.c == 1` après le cas borné | Le séjour moyen vaut `1 / (μ − λ)`. On en déduit la population `λ × E[S]` et l’attente `E[S] − 1/μ`, écrite `rho * s` dans le code. |
| M/M/c | Boucle qui met à jour `b`, puis variable `attente` | La récurrence d’Erlang B évite de calculer de grandes puissances et factorielles. La conversion vers Erlang C fournit la **probabilité** d’attendre. En la divisant par `cμ − λ`, on obtient la **durée moyenne** d’attente. |
| M/M/1/K | Fonction `finie()` | Le programme attribue des poids aux états de 0 à K clients puis les divise par leur somme. En surcharge, il part de K pour éviter des poids trop grands. Quand λ = μ, tous les états ont le même poids. |

**Contrôle rapide au démarrage.** Avec λ = 8/s et μ = 10/s en M/M/1, l’utilisation théorique vaut 0,8. Le séjour vaut 1 / (10 − 8) = 0,5 s, l’attente vaut 0,4 s et la population moyenne vaut 8 × 0,5 = 4 clients. Il n’y a aucun refus. Compare ces valeurs à la colonne « Théorie » de la fenêtre.

### 5. Les expériences dans [src/main.c](src/main.c)

| Fonction | Rôle |
|---|---|
| `main()` et `lire()` | Affichent le menu texte et valident les saisies. L’option `--etude` lance directement les expériences sans demander de saisie. |
| `calcul()` | Appelle `simuler()` puis `theorie()`. Pour chaque indicateur, `fabs(emp[i] - th[i])` donne l’écart absolu. La fonction écrit dans le terminal ou dans le CSV fourni. |
| `ouvrir()` et `fermer()` | Créent les fichiers, écrivent les noms des colonnes et contrôlent les erreurs d’écriture. Un nouveau calcul remplace les anciens CSV. |
| `experiences()` | Fait varier N, puis la charge, puis les couples débit et nombre de serveurs. Pour le web, le premier nombre de serveurs stable qui respecte la cible de 0,120 s est retenu séparément pour la théorie et la simulation. |

### 6. La fenêtre dans [interface/filelab.c](interface/filelab.c)

Pour suivre un clic sur **Lancer la simulation**, ouvre les fonctions dans cet ordre.

1. `wWinMain()` crée la fenêtre Windows, effectue le premier calcul et attend les messages du système.
2. `proc()` reçoit les messages. Au clic, `hit()` identifie le bouton à partir de ses coordonnées. Au clavier, `key()` interprète les flèches, Entrée et Échap.
3. `activate()` exécute l’action sélectionnée. `padClick()` gère le pavé numérique. `run()` vérifie les paramètres, lance `simuler_trace()`, appelle `theorie()` et conserve le dernier résultat valide.
4. `paint()` redessine la fenêtre. `controls()` affiche les paramètres, `plot()` dessine la population en escalier et `results()` remplit le tableau. `dirty()` signale les réglages modifiés depuis le dernier calcul.

Le menu **Études et fichiers** passe par `studyClick()`. Il peut ouvrir un document existant ou démarrer `simulateur-cli.exe --etude` dans un processus sans fenêtre de terminal. Le message `WM_TIMER` permet de vérifier périodiquement si les calculs sont terminés.

### 7. Les vérifications dans [tests/tests.c](tests/tests.c)

`essai()` exécute une simulation et utilise `assert()` pour vérifier des propriétés qui doivent toujours être vraies, par exemple `servis + refuses == N`. `proche()` vérifie qu’un écart reste inférieur à une tolérance. Le `main()` de ce fichier lance les cas de test dans un exécutable séparé.

Deux tests sont particulièrement utiles à expliquer. Avec **N = 1**, le serveur reste libre jusqu’à la toute première arrivée. L’utilisation observée vaut donc zéro, même si le séjour est positif. Avec **M/M/c et c = 1**, la même graine et les mêmes paramètres doivent produire les mêmes mesures qu’en M/M/1.

## À quoi servent les autres fichiers ?

| Fichier | Fonction et raison de sa présence |
|---|---|
| [README.md](README.md) | Ce guide rassemble les explications, le mode d’emploi et le cahier des charges. |
| [simulateur.exe](simulateur.exe) | Application Windows compilée depuis `interface/filelab.c` et les trois modules de calcul. C’est le fichier à ouvrir pour la démonstration. |
| [simulateur-cli.exe](simulateur-cli.exe) | Programme compilé avec `src/main.c`. Il permet aussi à l’interface de lancer les études en arrière-plan. |
| [verification.exe](verification.exe) | Exécute les contrôles de `tests/tests.c`. Il faut le recompiler après une modification du moteur pour tester le nouveau code. |
| [lancer.cmd](lancer.cmd) | Se place dans le dossier du projet et ouvre l’application graphique. Le double-clic direct sur `simulateur.exe` suffit. |
| [interface/compiler.cmd](interface/compiler.cmd) | Lance GCC pour construire les trois exécutables sous Windows, intègre l’icône avec `windres`, puis exécute les tests. |
| [interface/logo.ico](interface/logo.ico) | Contient l’icône de la fenêtre et de l’exécutable. |
| [interface/logo.rc](interface/logo.rc) | Indique au compilateur de ressources quelle icône incorporer. Le fichier intermédiaire `logo.o` est supprimé après compilation. |
| [interface/apercu.png](interface/apercu.png) | Capture du tableau de bord affichée dans ce guide. L’application dessine elle-même son écran. |
| [resultats/convergence.csv](resultats/convergence.csv) | Permet de comparer les écarts quand N augmente, à paramètres fixes pour chaque modèle. |
| [resultats/comparaison.csv](resultats/comparaison.csv) | Sert à étudier l’évolution de la population et du séjour quand la charge augmente. |
| [resultats/web.csv](resultats/web.csv) | Donne les résultats par débit et par nombre de serveurs. Pour retrouver le minimum, filtrer un débit et chercher le plus petit c avec `S_th ≤ 0,120`, puis vérifier `S_emp`. |
| [courbes/graphiques.gnuplot](courbes/graphiques.gnuplot) | Lit les deux premiers CSV, sélectionne les colonnes et trace les trois images ci-dessous. Il faut le relancer après un changement des expériences pour actualiser ces images. |
| [courbes/convergence.png](courbes/convergence.png) | Montre l’écart absolu des cinq indicateurs selon N. Une remontée ponctuelle est possible à cause des fluctuations aléatoires. |
| [courbes/population.png](courbes/population.png) | Compare E[X] simulé et théorique selon la charge offerte par serveur. |
| [courbes/sejour.png](courbes/sejour.png) | Compare E[S] simulé et théorique selon la charge. Le séjour comprend l’attente et le service. |
| [rapport.pdf](rapport.pdf) | Présente la méthode, les résultats, leurs limites et la justification de la cible web. Les calculs de l’application ne le réécrivent pas. |
| `Mini-projet-3.zip` | Archive de distribution qui regroupe les sources, les exécutables, ce guide et les résultats. Il faut l’extraire pour conserver les chemins entre les fichiers. |

Les dossiers locaux `tmp/` et `.github/modernize/` sont exclus de l’archive. Le premier contient des outils et fichiers de travail, dont le compilateur local, des essais graphiques et le script de préparation du rapport. Le second contient des fichiers d’outillage de développement. Aucun des deux n’est requis pour utiliser les exécutables fournis.

## Où modifier le projet ?

| Objectif | Point de départ |
|---|---|
| Changer les valeurs proposées au démarrage | `settings[]` dans `interface/filelab.c`. Adapter aussi la branche `RESET` de `activate()` pour que Réinitialiser reste cohérent. |
| Changer le nombre d’événements visibles | `NB_POINTS` dans `include/simulation.h`. Cette limite est indépendante du nombre d’arrivées N. |
| Modifier la gestion FIFO, le refus ou le vidage | `ajouter()`, `retirer()` et `simuler_trace()` dans `src/simulation.c`. Vérifier ensuite les tests. |
| Changer les tailles d’essai ou l’objectif web | `experiences()` dans `src/main.c`. Adapter aussi les libellés, régénérer les données et mettre à jour le rapport si la cible change. |
| Modifier l’apparence du tableau de bord | `controls()`, `plot()` et `results()` dans `interface/filelab.c`. Les figures du rapport dépendent de Gnuplot. |

## FileLab · Démarrage sous Windows 64 bits

Extraire toute l’archive, puis double-cliquer sur **`simulateur.exe`**. L’application fonctionne hors ligne, sans commande et sans installation. Une première simulation de 100 000 arrivées s’affiche dès l’ouverture.

![Tableau de bord de FileLab](interface/apercu.png)

| Action | Clavier | Souris |
|---|---|---|
| Parcourir les réglages et boutons | ↑ ↓ | Cliquer sur la commande |
| Choisir le modèle | ← → sur la ligne des modèles | Cliquer sur le modèle |
| Ajuster une valeur | ← → | Cliquer sur − ou + |
| Saisir une valeur précise | Entrée sur la valeur, puis flèches et Entrée sur le pavé | Cliquer sur la valeur, puis sur les chiffres et Valider |
| Exécuter le calcul | Entrée sur Lancer la simulation | Cliquer sur Lancer la simulation |
| Revenir ou quitter | Échap puis confirmer si nécessaire | Annuler, Retour ou croix de la fenêtre |

Les taux λ et μ sont exprimés par seconde. **Volume N** désigne le nombre d’arrivées simulées. Les flèches changent N par puissances de dix. Le pavé permet de choisir tout entier de 1 à 1 000 000. L’interface accepte jusqu’à 256 serveurs, une capacité de 1 000 000 et des taux positifs jusqu’à 99 999/s. Pour M/M/c, régler c. Pour M/M/1/K, régler K en incluant la place de service.

Le graphique montre la population au début du cycle, jusqu’à 240 événements, vidage compris pour les petits essais. Le tableau couvre la simulation complète selon les fenêtres décrites dans le cahier des charges. Les probabilités et l’utilisation sont des fractions entre 0 et 1. Si les paramètres changent, les mesures précédentes restent visibles jusqu’au prochain lancement. Réinitialiser restaure les réglages du modèle sélectionné et relance le calcul.

**Études et fichiers** permet de recalculer les trois CSV de référence, d’ouvrir leur dossier et de consulter les courbes livrées ou le [rapport PDF](rapport.pdf). Le calcul utilise `simulateur-cli.exe` en arrière-plan. Conserver ce fichier à côté de l’application. Les études utilisent les réglages fixes indiqués ci-dessous. Le rapport et les images fournis restent inchangés.

## Compilation et mode terminal facultatif

Sous Windows avec GCC MinGW-w64 et windres, `interface/compiler.cmd` construit les deux exécutables et lance les tests du moteur. Le code graphique Win32 se trouve dans `interface/filelab.c`. La commande suivante construit uniquement la version terminal portable.

```sh
gcc -std=c11 -O2 -Wall -Wextra -Iinclude src/*.c -o simulateur-cli -lm
./simulateur-cli
```

Le menu propose trois simulations personnalisées et une étude complète. Entrer les taux dans la même unité de temps avec un point décimal. Pour reproduire le cas à trois serveurs, saisir successivement `2`, `3`, `10`, `24` et `1000000` (modèle, c, μ, λ, N). Pour le modèle borné, le menu demande K à la place de c. Le programme affiche les cinq mesures, les références théoriques et les écarts absolus. Les modèles infinis demandent une nouvelle valeur de λ en cas d’instabilité.

### Reproduire les résultats

Dans le terminal, le choix 4 ou la première commande ci-dessous régénère les trois CSV. La deuxième commande requiert Gnuplot avec le terminal pngcairo et recrée les figures. Lancer ces commandes à la racine en conservant les dossiers `resultats` et `courbes`. Sous PowerShell, ajouter le suffixe `.exe` au nom du simulateur.

```sh
./simulateur-cli --etude
gnuplot courbes/graphiques.gnuplot
```

| Fichier | Contenu |
|---|---|
| [Convergence](resultats/convergence.csv) | 4 tailles pour chacun des couples (λ, μ) suivants en s⁻¹ — (8, 10), (24, 10) avec c = 3, (12, 10) avec K = 8 |
| [Comparaison](resultats/comparaison.csv) | 67 points de charge par pas de 0,05, de 0,10 à 0,95 et jusqu’à 1,60 pour K = 8 |
| [Serveur web](resultats/web.csv) | 35 configurations stables, μ = 10/s, λ de 5 à 45/s par pas de 10, c de 1 à 9, cible de séjour moyen ≤ 120 ms |

Les deux dernières séries utilisent un million d’arrivées par point. La graine SplitMix64 est fixe par modèle pour la convergence et le balayage, et par débit pour le web. Les essais de convergence partagent donc un début de trajectoire. Les chiffres des CSV utilisent le point décimal et la virgule comme séparateur. Les suffixes `_th`, `_emp` et `_abs` identifient la théorie, la mesure et l’écart absolu. La colonne `charge` vaut λ/(cμ), K = 0 désigne une capacité infinie, et les temps sont en secondes. Les colonnes `observation` et `fin` indiquent respectivement la dernière arrivée et le dernier départ.

Consulter les figures de [convergence](courbes/convergence.png), de [population](courbes/population.png) et de [séjour](courbes/sejour.png).

### Vérification du simulateur

```sh
gcc -std=c11 -O2 -Wall -Wextra -Iinclude tests/tests.c src/simulation.c src/theorie.c src/exponentielle.c -o verification -lm
./verification
```

Les tests contrôlent le générateur, les identités de conservation, les bornes des mesures, le vidage, le blocage à K = 1, le cas λ = μ à capacité finie et l’équivalence des modèles à un serveur. À un million d’arrivées, ils vérifient aussi des tolérances de 3 % pour les moyennes et de 0,005 en valeur absolue pour les probabilités et l’utilisation sur les cas de test. Ces tolérances servent à détecter des régressions avec les graines choisies.

## Cahier des charges initial

Le guide ci-dessus tient compte de la demande ultérieure d’une interface graphique et du nouveau nom du binaire de terminal.

## 1. Présentation du projet

- **Module :** Systèmes embarqués et temps réel
- **Thème :** Chapitre 9 — Théorie des files d’attente
- **Langage obligatoire :** C
- **Type de projet :** Simulation par événements discrets

Le projet consiste à développer un simulateur permettant de reproduire le fonctionnement des systèmes de files d’attente, de mesurer leurs performances et de comparer les résultats expérimentaux aux formules mathématiques de la théorie des files d’attente.

Le programme simule des clients qui arrivent, attendent éventuellement leur tour, sont servis puis quittent le système. Le temps est virtuel : aucun serveur réel ni aucune attente réelle ne sont nécessaires.

## 2. Objectifs

- Simuler les trois modèles de files d’attente demandés.
- Générer les intervalles entre arrivées et les durées de service selon des lois exponentielles.
- Gérer les arrivées et les départs par événements discrets.
- Calculer automatiquement les indicateurs de performance.
- Vérifier les résultats par comparaison avec les formules analytiques.
- Étudier la convergence des résultats en fonction du nombre de tirages.
- Étudier le dimensionnement d’un système à plusieurs serveurs.

## 3. Modèles à simuler

| Modèle | Nombre de serveurs | Capacité totale | Comportement |
|---|---:|---|---|
| M/M/1 | 1 | Infinie | Les clients attendent si le serveur est occupé. |
| M/M/c | c | Infinie | Un client utilise un serveur libre ou attend. |
| M/M/1/K | 1 | K clients | Un client est refusé si le système est plein. |

La discipline de service retenue est FIFO (premier arrivé, premier servi). Dans le modèle M/M/1/K, la capacité K inclut le client éventuellement en service.

## 4. Exigences fonctionnelles

### 4.1. Configuration

Le programme doit permettre de définir :

- `lambda` (λ) : taux moyen d’arrivée des clients ;
- `mu` (μ) : taux moyen de service par serveur ;
- `c` : nombre de serveurs pour M/M/c ;
- `K` : capacité maximale pour M/M/1/K ;
- `N` : nombre d’arrivées à simuler.

Les taux doivent être strictement positifs, et c, K et N doivent être des entiers positifs. Pour les modèles à capacité infinie, la comparaison en régime stationnaire exige λ < μ pour M/M/1 et λ < cμ pour M/M/c.

### 4.2. Générateur exponentiel

Implémenter la méthode de la transformée inverse :

```text
X = -ln(U) / taux
```

U est un nombre aléatoire uniforme strictement compris entre 0 et 1. Utiliser λ pour les intervalles entre arrivées et μ pour les durées de service.

### 4.3. Moteur de simulation

Le moteur doit :

1. Initialiser l’horloge virtuelle, les serveurs et la file d’attente.
2. Déterminer la prochaine arrivée et le prochain départ (le plus proche parmi les serveurs occupés).
3. Sélectionner l’événement dont la date est la plus petite.
4. Mettre à jour les statistiques temporelles puis avancer l’horloge virtuelle.
5. Traiter l’arrivée ou le départ et mettre à jour l’état du système.
6. Répéter jusqu’au nombre d’arrivées prévu.
7. Terminer le service des clients admis encore présents afin de mesurer leurs temps de séjour et d’attente, puis afficher les résultats.

Aucun `sleep()` n’est nécessaire. Pour les statistiques temporelles stationnaires, utiliser la fenêtre d’observation jusqu’à la dernière arrivée, sans y inclure la phase finale de vidage.

## 5. Indicateurs de performance

| Indicateur | Signification | Calcul empirique |
|---|---|---|
| E[X] | Nombre moyen de clients dans le système | Aire sous la courbe du nombre de clients / durée d’observation |
| E[S] | Temps moyen de séjour | Somme des temps de séjour / nombre de clients servis |
| E[W] | Temps moyen d’attente | Somme des temps d’attente / nombre de clients servis |
| PB | Probabilité de blocage | Nombre de clients refusés / nombre total d’arrivées |
| ρ | Taux d’utilisation réel | Temps cumulé d’occupation des serveurs / (c × durée d’observation) |

Le temps de séjour correspond au temps d’attente plus le temps de service. Les moyennes de séjour et d’attente concernent uniquement les clients admis.

## 6. Validation théorique

### 6.1. M/M/1 (λ < μ)

```text
ρ = λ / μ
E[X] = ρ / (1 - ρ)
E[S] = 1 / (μ - λ)
E[W] = E[S] - 1 / μ
PB = 0
```

### 6.2. M/M/c (λ < cμ)

```text
a = λ / μ
ρ = a / c
P0 = 1 / [ somme(n=0 à c-1, a^n/n!) + a^c/(c! × (1-ρ)) ]
Pattente = P0 × a^c/(c! × (1-ρ))
E[W] = Pattente / (cμ - λ)
E[S] = E[W] + 1/μ
E[X] = λ × E[S]
PB = 0
```

### 6.3. M/M/1/K

Soit r = λ/μ, la charge offerte. Pour r ≠ 1 :

```text
P(n) = (1-r) × r^n / (1-r^(K+1)), pour n = 0 à K
```

Pour r = 1, P(n) = 1/(K+1).

```text
PB = P(K)
λ_effectif = λ × (1-PB)
ρ_utilisation = 1-P(0)
E[X] = somme(n=0 à K, n × P(n))
E[S] = E[X] / λ_effectif
E[W] = E[S] - 1/μ
```

Pour chaque modèle, afficher les résultats théoriques et empiriques ainsi que leur écart absolu. L’écart relatif peut être calculé lorsque la valeur théorique est non nulle.

## 7. Analyse de convergence et courbes

Effectuer des simulations avec les tailles suivantes :

| Test | Nombre d’arrivées N |
|---|---:|
| 1 | 1 000 (10³) |
| 2 | 10 000 (10⁴) |
| 3 | 100 000 (10⁵) |
| 4 | 1 000 000 (10⁶) |

Pour chaque modèle, comparer les indicateurs théoriques et empiriques et analyser l’évolution des écarts. La convergence n’est pas nécessairement monotone ; les fluctuations aléatoires et l’état initial doivent être pris en compte.

Produire avec Gnuplot :

- les courbes de convergence en fonction de N ;
- les courbes E[X] théorique et empirique en fonction de la charge offerte ;
- les courbes E[S] théorique et empirique en fonction de la charge offerte.

Pour M/M/1/K, distinguer la charge offerte λ/μ de l’utilisation réelle du serveur. Les résultats nécessaires aux graphiques seront exportés en CSV.

## 8. Étude de cas — Dimensionnement d’un serveur web

Assimiler les requêtes HTTP à des clients et les instances de traitement à des serveurs. Faire varier le taux d’arrivée λ et le nombre de serveurs c pour étudier leur influence sur le temps d’attente et le temps de séjour.

Comparer plusieurs configurations stables et déterminer le plus petit nombre de serveurs permettant de respecter un objectif de temps de réponse choisi et justifié dans le rapport. Cette étude reste une simulation : aucune application web réelle n’est requise.

## 9. Technologies et contraintes techniques

| Outil | Utilisation |
|---|---|
| C | Développement du simulateur et calcul des indicateurs |
| GCC | Compilation |
| Bibliothèque standard C (`stdlib.h`, `math.h`, `stdio.h`, etc.) | Génération aléatoire, calculs et entrées/sorties |
| Gnuplot | Génération des graphiques |
| CSV | Exportation des données expérimentales |

Le simulateur fonctionne dans le terminal, sans dépendance à une interface graphique ou à un service réseau. Le moteur traite les événements séquentiellement dans l’ordre chronologique, sans attente réelle. Les structures de données doivent permettre de traiter jusqu’à un million d’arrivées sans stockage inutile de tous les événements.

## 10. Organisation proposée des fichiers

```text
mini-projet-3/
├── README.md
├── src/
│   ├── main.c
│   ├── exponentielle.c
│   ├── simulation.c
│   └── theorie.c
├── include/
│   ├── exponentielle.h
│   ├── simulation.h
│   └── theorie.h
├── resultats/
│   ├── convergence.csv
│   └── comparaison.csv
├── courbes/
│   └── graphiques.gnuplot
└── rapport.pdf
```

Cette structure est indicative ; le fichier `simulation.c` peut regrouper le moteur commun aux trois modèles.

Commande de compilation prévue depuis la racine du projet :

```bash
gcc -std=c11 -O2 -Wall -Wextra -Iinclude src/*.c -o simulateur-cli -lm
```

Exécution sous Linux :

```bash
./simulateur-cli
```

Ces commandes seront utilisables une fois les sources implémentées.

## 11. Tests et critères de validation

- Vérifier que le générateur produit des durées positives et une moyenne proche de 1/taux.
- Vérifier les trois modèles avec des paramètres valides.
- Vérifier qu’un client est refusé lorsque M/M/1/K atteint K clients.
- Vérifier que M/M/c avec c = 1 correspond à M/M/1.
- Vérifier que le nombre d’arrivées est égal au nombre de clients admis plus le nombre de clients refusés.
- Vérifier que les temps d’attente sont positifs ou nuls et inférieurs ou égaux aux temps de séjour.
- Vérifier que les probabilités et le taux d’utilisation réel sont compris entre 0 et 1.
- Réaliser les quatre tailles de simulation et comparer les résultats analytiques et expérimentaux.
- Produire les courbes et justifier les écarts observés.

## 12. Planning

| Semaine | Travail attendu |
|---|---|
| S1 | Générateur exponentiel et boucle d’événements |
| S2 | Implémentation et validation de M/M/1 |
| S3 | Implémentation et validation de M/M/c et M/M/1/K |
| S4 | Analyse de convergence, courbes et étude de cas |
| S5 | Rapport final et préparation de la soutenance |

## 13. Livrables

- Code source complet du simulateur en C.
- Fichier README décrivant le projet et son utilisation.
- Résultats expérimentaux des quatre tailles de simulation.
- Courbes de convergence et de comparaison théorique/empirique.
- Étude de cas sur le dimensionnement d’un serveur web.
- Rapport final présentant la méthode, les résultats, leur analyse et la conclusion.

## 14. Périmètre du projet

Le projet se limite au cahier des charges principal. Aucune application web, interface graphique, programmation multithread, communication par sockets ou pipes, ni autre extension facultative n’est prévue. La priorité est donnée à la correction du simulateur, à son efficacité et à la validation mathématique des résultats.





## remarque : 
tu peux créer une interface simple dans laquelle l'utilisateur choisit les paramètres et appuie sur Démarrer la simulation. Ensuite, le programme fait tout automatiquement.
Tu peux même afficher une animation des clients qui arrivent, attendent et quittent la file, si tu souhaites rendre ton projet plus visuel. 
