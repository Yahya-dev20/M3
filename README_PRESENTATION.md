# FileLab — Soutenance à trois en 13 minutes

**12 diapositives, 4 par personne, 4 min 20 s chacun.** Les deux passages de parole sont compris dans les 13 minutes. Les questions du jury viennent après.

| Intervenant | Diapositives | Horloge | Sujet |
|---|---|---|---|
| Personne 1 | 1 à 4 | 00:00 à 04:20 | Le problème, les modèles et un exemple à trois clients |
| Personne 2 | 5 à 8 | 04:20 à 08:40 | Le moteur en C, les mesures et la démonstration de FileLab |
| Personne 3 | 9 à 12 | 08:40 à 13:00 | La validation, la convergence et le choix du nombre de serveurs |

**Mode d’emploi.** Dans PowerPoint, reprendre comme titre le texte qui suit le numéro de chaque diapositive. Copier uniquement le bloc **À projeter** sur la diapositive. Placer le **Texte oral** dans les notes du présentateur. Les **Repères** servent à la répétition. Remplacer les trois noms entre crochets sur la couverture.

**Mise en page.** Utiliser un format 16:9, des titres de 32 points et du texte de 20 à 24 points. Réserver le turquoise de FileLab aux valeurs à retenir. Reproduire les tableaux avec les outils de PowerPoint. Les schémas indiquent la disposition et les libellés à conserver.

## Personne 1 · Comprendre le problème

### 1. FileLab, simulateur de files d’attente

**00:00 à 00:35 · 35 s**

**À projeter**

Simulation en C des modèles M/M/1, M/M/c et M/M/1/K

Systèmes embarqués et temps réel  
Mini-projet n° 3

[Prénom et nom 1], [Prénom et nom 2], [Prénom et nom 3]

**Texte oral**

Bonjour à toutes et à tous. Imaginez un site qui reçoit quarante-cinq requêtes par seconde. Chaque serveur peut en traiter dix par seconde en moyenne. Cinq serveurs semblent donc suffisants. Mais si nous voulons aussi garantir un temps de réponse moyen inférieur à cent vingt millisecondes, est-ce encore vrai ? C’est la question que nous avons étudiée avec FileLab, notre simulateur de files d’attente développé en langage C.

**Repère** Après « cinq serveurs », regarder le jury une seconde avant de poser la question.

### 2. Pourquoi une requête doit-elle attendre ?

**00:35 à 01:45 · 1 min 10 s**

**À projeter**

Même si la capacité moyenne dépasse le débit d’arrivée, plusieurs requêtes peuvent arriver pendant que tous les serveurs travaillent. Elles attendent alors leur tour.

```text
Arrivées        File commune              Traitement          Départs
                   FIFO              ┌── Serveur 1 ──┐
   λ    ────►  [ C ] [ B ]  ────────┤                ├────► Réponses
                                     └── Serveur 2 ──┘
```

**Temps de séjour = attente en file + durée de service**

- λ indique le nombre moyen d’arrivées par seconde.
- μ indique le nombre moyen de clients qu’un serveur occupé traite par seconde.

**Texte oral**

Pour comprendre d’où vient le délai, suivons une requête. Sur ce schéma, les deux serveurs travaillent déjà. La requête B est arrivée avant C. Quand un serveur se libère, B passe donc en premier. C’est la règle FIFO, autrement dit premier arrivé, premier servi.

Pour B, le chronomètre démarre dès son arrivée. Il continue pendant l’attente, puis pendant le traitement. La somme de ces deux durées s’appelle le temps de séjour. C’est cette durée que nous cherchons à limiter.

Revenons au site web. Les requêtes ne se répartissent pas régulièrement sur chaque seconde. Plusieurs peuvent arriver presque ensemble, puis laisser un moment de calme. Un serveur peut donc être libre une partie du temps alors que certains clients ont dû attendre. C’est ce que la seule comparaison des débits moyens ne montre pas.

**Repère** Montrer B, puis le premier serveur disponible. Le schéma illustre une file commune à deux serveurs.

### 3. Trois modèles pour trois configurations

**01:45 à 03:00 · 1 min 15 s**

**À projeter**

| Modèle | Serveurs | Capacité totale | Quand tous les serveurs travaillent |
|---|---:|---|---|
| M/M/1 | 1 | Illimitée | Le client attend. |
| M/M/c | c | Illimitée | Le client rejoint la file commune. |
| M/M/1/K | 1 | K clients | Le client attend si une place reste libre. Sinon, le système le refuse. |

Pour une file illimitée, le régime stationnaire exige **λ < cμ**. Dans le modèle borné, **K inclut le client en service**.

**Texte oral**

Les deux premières lettres M décrivent les hypothèses du modèle. Les intervalles entre deux arrivées suivent une loi exponentielle, tout comme les durées de service. Le nombre qui suit indique combien de serveurs peuvent travailler en parallèle.

Dans le premier modèle, un seul serveur traite tous les clients. Avec plusieurs serveurs, nous pouvons répartir la charge. Pour ces deux modèles, la file peut grandir sans limite. Pour obtenir des moyennes stables à long terme, il faut donc que le débit d’arrivée reste strictement inférieur à la capacité totale de traitement.

Le troisième modèle change une règle importante. Le système dispose d’un nombre limité de places. Il peut recevoir plus de demandes que le serveur ne peut en traiter, mais il doit alors en refuser une partie. Une place occupée par un client en service compte déjà dans cette limite.

**Repère** Insister sur la différence entre c, qui compte les serveurs, et K, qui compte toutes les places.

### 4. Deux places pour trois clients

**03:00 à 04:20 · 1 min 20 s**

**À projeter**

Exemple M/M/1/K avec K = 2. Le système possède une place en service et une place en attente.

```text
Temps (s)   0      1      2      3      4      5      6
                   ├──── service A ─────┤
                          ├─ attente B ─┼─ service B ─┤
                                 × C refusé
```

- B attend 2 s et reste 4 s dans le système.
- Le système refuse une arrivée sur trois, soit **33,3 %**.
- La dernière arrivée a lieu à 3 s. Le dernier départ a lieu à 6 s.

**Texte oral**

Prenons un exemple très court avec deux places au total. À la première seconde, A arrive et commence un service de trois secondes. À la deuxième seconde, B arrive. Il trouve le serveur occupé et prend la seule place disponible dans la file.

À la troisième seconde, C se présente. A est toujours en service et B attend. Le système est plein, donc C repart immédiatement. Sur les trois demandes, une seule a été refusée.

À la quatrième seconde, A termine et B commence son traitement. B quitte le système à la sixième seconde. Il a donc attendu deux secondes et passé quatre secondes au total dans le système.

Cet exemple pose une question de programmation. Si nous arrêtons tout à la dernière arrivée, comment connaître le séjour complet de B ? La suite de notre présentation montre comment le moteur résout ce problème.

**Repère** Montrer successivement les dates 3 s et 6 s. Personne 2 prend la parole à **04:20**.

## Personne 2 · Construire et vérifier le simulateur

### 5. L’horloge avance au prochain événement

**04:20 à 05:25 · 1 min 05 s**

**À projeter**

```text
Prochaine arrivée             Premier départ prévu
          └──────────────┬──────────────┘
                         ▼
            Choisir la date la plus proche
                         ▼
          Mesurer l’intervalle qui vient de finir
                         ▼
             Avancer l’horloge virtuelle
                         ▼
               Traiter l’événement
```

Après la dernière arrivée, le moteur termine les services des clients admis.

**Texte oral**

Pour connaître le séjour de B, nous laissons le serveur finir son travail après la dernière arrivée. Le simulateur utilise une horloge virtuelle. Il peut donc passer directement de la quatrième à la sixième seconde.

Dans notre programme en C, la fonction principale du moteur s’appelle simuler trace. Elle compare la date de la prochaine arrivée aux dates de fin des services en cours. Elle choisit la plus proche. Si deux dates coïncident, elle traite le départ en premier.

Entre deux événements, la population reste constante. Nous pouvons donc calculer sa contribution aux statistiques avant de modifier la file. Ensuite, le moteur traite l’arrivée ou le départ et recommence. Il s’arrête quand les arrivées prévues ont toutes eu lieu et que le système est vide.

**Repère** Suivre le schéma de haut en bas. La fonction s’écrit `simuler_trace()` dans [src/simulation.c](src/simulation.c).

### 6. Comment le programme génère les durées

**05:25 à 06:40 · 1 min 15 s**

**À projeter**

**Durée = −ln(U) / taux**, avec 0 < U < 1

| Tirage | Taux utilisé | Durée moyenne |
|---|---|---|
| Intervalle entre deux arrivées | λ | 1 / λ |
| Durée d’un service | μ | 1 / μ |

Avec μ = 10/s, un service dure en moyenne **100 ms**. Pour U = 0,5, le tirage donne environ **69,3 ms**.

**Texte oral**

Pour créer les dates que le moteur compare, nous avons besoin de durées aléatoires. Prenons un serveur qui traite en moyenne dix requêtes par seconde. Un service dure donc cent millisecondes en moyenne. Si on attribuait exactement cette durée à chaque client, on supprimerait une partie de la variabilité que nous voulons étudier.

Notre générateur produit un nombre uniforme strictement compris entre zéro et un. Nous appliquons ensuite la formule affichée, qu’on appelle la méthode de la transformée inverse. Avec un tirage de zéro virgule cinq, le service dure environ soixante-neuf millisecondes. Le suivant peut durer plus longtemps.

La même fonction sert aux arrivées. Seul le taux change. Enfin, nous conservons la graine du générateur. En réutilisant cette graine avec les mêmes paramètres, nous pouvons reproduire une expérience et vérifier qu’une modification du programme conserve les résultats attendus.

**Repère** Pointer les deux taux puis les deux durées. La formule se trouve dans [src/exponentielle.c](src/exponentielle.c).

### 7. Cinq mesures et deux dates de fin

**06:40 à 07:40 · 1 min**

**À projeter**

| Indicateur | Calcul | Exemple à trois clients |
|---|---|---:|
| Population moyenne E[X] | Aire de population / durée observée | 1 client |
| Utilisation | Temps occupé / (c × durée observée) | 66,7 % |
| Blocage PB | Refus / arrivées | 33,3 % |
| Attente moyenne E[W] | Somme des attentes / clients servis | 1 s |
| Séjour moyen E[S] | Somme des séjours / clients servis | 3,5 s |

L’observation s’arrête à **3 s**. Le dernier service se termine à **6 s**.

**Texte oral**

Reprenons notre exemple. Pendant les trois premières secondes, le système contient successivement zéro, un puis deux clients. Chaque situation dure une seconde. La population moyenne vaut donc un client. Sur ces trois secondes, le serveur travaille pendant deux secondes, soit environ soixante-sept pour cent du temps.

À la troisième seconde, nous arrêtons ces deux mesures. Le moteur poursuit pourtant les services pour calculer les temps individuels. A n’a pas attendu et B a attendu deux secondes. L’attente moyenne vaut donc une seconde. Leurs séjours durent trois et quatre secondes, ce qui donne trois secondes et demie en moyenne. C intervient uniquement dans le calcul des refus parmi les arrivées.

**Repère** Marquer une courte pause avant « À la troisième seconde ». Garder le tableau visible pendant toute l’explication.

### 8. FileLab compare les mesures à la théorie

**07:40 à 08:40 · 1 min**

**À projeter**

![Écran de FileLab avec le modèle M/M/1 et 100 000 arrivées](interface/apercu.png)

M/M/1 avec λ = 8/s, μ = 10/s et N = 100 000. Le séjour moyen atteint **491 ms** en simulation, contre **500 ms** en théorie.

**Texte oral**

Voici l’écran de FileLab au démarrage. À gauche, nous avons choisi un serveur, huit arrivées par seconde et une capacité de traitement de dix clients par seconde. Nous pouvons changer ces valeurs avec les flèches et la touche Entrée, ou directement à la souris.

En haut, la courbe montre les deux cent quarante premiers événements. Le tableau du bas utilise les cent mille arrivées. Regardez la ligne du séjour moyen. Pour un seul serveur, la théorie donne un divisé par la différence entre dix et huit, soit une demi-seconde. Nous obtenons environ neuf millisecondes de moins.

Est-ce que cet écart diminue toujours avec davantage de clients ? Voyons maintenant les résultats de nos essais.

**Repère** Insérer la [capture originale](interface/apercu.png) en grand. Pointer la ligne « Séjour moyen (s) ». Utiliser la capture plutôt qu’une démonstration improvisée pour tenir l’horaire. Passage de parole à **08:40**.

## Personne 3 · Interpréter les résultats

### 9. Les écarts ne diminuent pas à chaque essai

**08:40 à 09:45 · 1 min 05 s**

**À projeter**

Écart absolu entre la population moyenne simulée et la valeur théorique, en clients. Le taux de service vaut 10/s par serveur.

| Modèle | 1 000 arrivées | 10 000 | 100 000 | 1 000 000 |
|---|---:|---:|---:|---:|
| M/M/1, λ = 8/s | 0,527 | 0,023 | 0,091 | 0,007 |
| M/M/3, λ = 24/s | 1,218 | 0,293 | **0,024** | **0,063** |
| M/M/1/8, λ = 12/s | 0,267 | 0,121 | 0,0015 | 0,017 |

Dans les trois modèles, l’écart final est inférieur à l’écart initial.

**Texte oral**

La réponse est non. Nous avons testé quatre tailles de simulation, de mille à un million d’arrivées. Ici, nous regardons la population moyenne. Chaque case donne la distance entre la mesure et la théorie, en nombre de clients. Plus elle est proche de zéro, plus l’accord est bon.

Regardez la deuxième ligne, celle des trois serveurs. L’écart descend jusqu’à vingt-quatre millièmes de client, puis remonte à soixante-trois millièmes. Pourtant, le dernier essai compte dix fois plus d’arrivées.

Le système démarre vide, ce qui influence surtout les premières mesures. Ensuite, une période de forte affluence peut faire attendre plusieurs clients de suite. Ces fluctuations expliquent pourquoi un essai plus long peut temporairement s’éloigner de la théorie.

**Repère** Pointer les deux valeurs en gras. Les chiffres proviennent de la colonne `X_abs` de [convergence.csv](resultats/convergence.csv). La [figure complète](courbes/convergence.png) est disponible pour les questions.

### 10. Que se passe-t-il quand la demande augmente ?

**09:45 à 10:45 · 1 min**

**À projeter**

![Séjour moyen théorique et simulé selon la charge offerte pour les trois modèles](courbes/sejour.png)

- À 95 % de charge, le séjour moyen simulé atteint **2,02 s** en M/M/1.
- Avec huit places et une charge offerte de 160 %, le serveur travaille **99,11 %** du temps et refuse **38,17 %** des demandes.

**Texte oral**

Les graphiques comparent la théorie, en bleu, et les simulations, en orange. À gauche, la courbe devient très raide quand le serveur approche de sa capacité. Il lui reste alors peu de temps libre pour résorber une file qui s’est formée.

À droite, le système possède huit places. La courbe du séjour monte moins vite, car le système refuse les nouveaux clients quand il est plein. Au dernier point, les demandes représentent cent soixante pour cent de la capacité de traitement. Le serveur, lui, travaille environ quatre-vingt-dix-neuf pour cent du temps.

Cette distinction est importante. Si nous regardions seulement le séjour des clients admis, nous passerions à côté de plus d’un tiers des demandes qui ont été refusées.

**Repère** Insérer [sejour.png](courbes/sejour.png) sur toute la largeur. Les axes verticaux ont des échelles différentes. Les pourcentages viennent de [comparaison.csv](resultats/comparaison.csv), colonnes `utilisation_emp` et `PB_emp`.

### 11. À 45 requêtes par seconde, il faut sept serveurs

**10:45 à 12:10 · 1 min 25 s**

**À projeter**

Objectif de séjour moyen côté serveur, hors réseau **≤ 120 ms**. Le service prend 100 ms en moyenne, ce qui laisse 20 ms pour l’attente.

| Débit (requêtes/s) | Minimum de serveurs | Séjour avec un serveur de moins | Séjour avec le minimum |
|---:|---:|---:|---:|
| 5 | 2 | 200,4 ms | 106,8 ms |
| 15 | 3 | 229,1 ms | 116,0 ms |
| 25 | 5 | 121,5 ms | 105,1 ms |
| 35 | 6 | 125,7 ms | 107,4 ms |
| **45** | **7** | **127,8 ms** | **108,7 ms** |

Séjours moyens simulés en M/M/c, avec un million de requêtes par configuration et μ = 10/s.

**Texte oral**

Nous pouvons maintenant répondre à la question du début. Nous avons choisi un objectif de cent vingt millisecondes en moyenne pour la partie serveur. Comme le traitement prend déjà cent millisecondes, nous accordons à l’attente vingt pour cent de cette durée, soit vingt millisecondes supplémentaires.

Pour chaque débit, nous avons testé les configurations stables jusqu’à neuf serveurs. Nous avons retenu le plus petit nombre qui respecte notre objectif. La théorie et la simulation donnent le même minimum pour les cinq débits.

Regardez la dernière ligne. À quarante-cinq requêtes par seconde, cinq serveurs suffisent pour que la file soit stable. Pourtant, le séjour moyen dépasse deux cent cinquante millisecondes. Même avec six serveurs, nous sommes encore à environ cent vingt-huit millisecondes.

Avec le septième serveur, l’attente moyenne passe de près de vingt-huit à moins de neuf millisecondes. Le séjour descend ainsi à environ cent neuf millisecondes. C’est la première configuration qui respecte notre objectif à ce débit.

**Repère** Montrer la dernière ligne de gauche à droite. Dans [web.csv](resultats/web.csv), à 45 requêtes/s, les séjours pour 5, 6 et 7 serveurs valent 254,3, 127,8 et 108,7 ms. Pour convertir les secondes en millisecondes, multiplier par 1 000.

### 12. La moyenne ne garantit pas chaque délai

**12:10 à 13:00 · 50 s**

**À projeter**

Pour les cinq débits étudiés, nous retenons **sept serveurs** si la capacité doit rester fixe. À 45 requêtes/s, le séjour moyen simulé est de **108,7 ms**.

- Certaines requêtes peuvent dépasser 120 ms même si la moyenne respecte l’objectif.
- Pour évaluer le risque de retard, il faudrait mesurer la proportion de requêtes qui dépassent 120 ms sur un trafic réel.

**Texte oral**

Au départ, nous pensions que cinq serveurs pourraient suffire. Notre simulation montre pourquoi il en faut sept pour tenir notre objectif moyen au débit le plus élevé.

Pour un système temps réel, il reste une distinction essentielle. Même si la moyenne est satisfaisante, certaines requêtes peuvent dépasser le délai. Notre étude repose sur des arrivées et des services aléatoires, avec une seule trajectoire par configuration.

Pour aller plus loin, nous pourrions répéter les essais avec plusieurs graines, puis comparer les résultats à un trafic réel et compter les dépassements.

Merci pour votre attention. Nous sommes à votre disposition pour vos questions.

**Repère** Commencer les remerciements vers **12:54**. Fin de la prise de parole à **13:00**.

---

## Fiche de répétition à garder hors des diapositives

| Personne | Durées successives des diapositives | Temps de parole prévu | Fin au chronomètre |
|---|---|---:|---:|
| 1 | 35 s + 70 s + 75 s + 80 s | 4 min 20 s | 04:20 |
| 2 | 65 s + 75 s + 60 s + 60 s | 4 min 20 s | 08:40 |
| 3 | 65 s + 60 s + 85 s + 50 s | 4 min 20 s | 13:00 |
| **Total** | **780 secondes** | **13 min 00 s** | **13:00** |

Le minutage des diapositives totalise exactement 13 minutes. La durée réelle dépend du débit de chacun, des pauses et des changements de personne. Pour la maîtriser, faites une répétition complète avec un seul chronomètre. Incluez les gestes et les deux transitions dans le temps de chaque personne.

- **Si vous êtes en avance**, laissez au public le temps de lire le tableau ou de suivre le schéma. Attendez le repère prévu pour passer la parole.
- **Si vous avez cinq secondes de retard**, la personne 1 peut omettre la phrase sur la partie du temps où le serveur reste libre, la personne 2 la règle d’égalité des dates et la personne 3 le commentaire sur les dix fois plus d’arrivées.
- **Pour la dernière répétition**, vérifiez les passages à 04:20 et 08:40, puis le début de la conclusion à 12:10. Laissez les questions pour après 13:00.

Les données et les figures proviennent du projet FileLab. Le [guide technique](README.md) et le [rapport](rapport.pdf) permettent de préparer les réponses aux questions du jury.
