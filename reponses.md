# TP11 — Sockets TCP : Réponses aux questions

---

## Exercice 1

### Question 1 — Expliquer le fonctionnement des deux programmes

**Serveur (serveur.c) :**

1. `socket()` crée un socket TCP (AF_INET, SOCK_STREAM).
2. `bind()` associe le socket à l'adresse locale et au port 8080.
3. `listen()` met le socket en mode écoute passive (file d'attente de 5 connexions max).
4. `accept()` bloque jusqu'à ce qu'un client se connecte ; il retourne un nouveau descripteur de fichier dédié à ce client.
5. Le serveur récupère la date/heure courante avec `time()` et la formate avec `strftime()`.
6. Il envoie la chaîne formatée au client via `send()`.
7. Il ferme la connexion avec `close(client_fd)` puis retourne à l'étape 4 pour attendre le prochain client.

**Client (client.c) :**

1. `socket()` crée un socket TCP.
2. `connect()` établit la connexion vers le serveur (IP 127.0.0.1, port 8080).
3. `recv()` reçoit la date/heure envoyée par le serveur.
4. Le client affiche le message reçu puis ferme le socket avec `close()`.

**Cycle de vie de la connexion TCP :**

```
Client                        Serveur
  |                              |
  |------- SYN ----------------->|  connect()
  |<------ SYN-ACK --------------|  accept()
  |------- ACK ----------------->|
  |                              |
  |<------ DATA (date/heure) ----|  send()
  |                              |
  |------- FIN ----------------->|  close(client_fd)
  |<------ FIN-ACK --------------|
```

---

### Question 5 — Commenter les résultats affichés

**Côté serveur :**
```
Serveur d'horodatage en écoute sur le port 8080...
Client connecté : 127.0.0.1
Connexion fermée.
```
Le serveur confirme qu'il a bien reçu une connexion depuis l'adresse de loopback (127.0.0.1), a envoyé la date/heure, puis a fermé la connexion proprement.

**Côté client :**
```
Connecté au serveur 127.0.0.1:8080
Reçu du serveur : Date et heure : 2026-05-29 11:56:02
```
Le client s'est connecté avec succès et a reçu l'horodatage du serveur. La date et l'heure correspondent bien à l'instant de la connexion. Dès la réception, le client se déconnecte automatiquement.

**Observation :** La connexion est éphémère — le serveur envoie exactement un message puis ferme. C'est un protocole de type requête/réponse minimaliste, similaire au protocole Daytime (RFC 867).

---

## Exercice 2

Les codes du serveur (`exercice2/serveur.c`) et du client (`exercice2/client.c`) ont été écrits et compilés avec succès.

**Fonctionnement du serveur itératif :**
- Le serveur tourne en boucle infinie sur le port 9000.
- À chaque itération : `accept()` → `recv()` → `send()` (écho du message) → `close()`.
- Il est dit **itératif** car il traite les clients **un par un** : le prochain client attend que le précédent soit terminé.

**Fonctionnement du client :**
- Le client se connecte au serveur, saisit un message au clavier via `fgets()`, l'envoie avec `send()`, attend l'écho avec `recv()`, l'affiche, puis se déconnecte.

**Résultat obtenu :**
```
Connecté au serveur. Entrez un message : Bonjour depuis le client!
Écho du serveur : Bonjour depuis le client!
```
Le serveur renvoie exactement le message reçu, sans modification.

---

## Exercice 3

Le serveur concurrent a été écrit dans `exercice3/serveur.c`.

### Question 1 — Modifications apportées au serveur

Par rapport au serveur itératif de l'exercice 2, les modifications sont :

1. **Appel à `fork()`** après chaque `accept()` : cela crée un processus fils pour traiter le client.
2. **Le processus père** ferme immédiatement son exemplaire du socket client (`close(client_fd)`) et retourne à `accept()` pour accepter de nouvelles connexions.
3. **Le processus fils** ferme son exemplaire du socket serveur (`close(server_fd)`), traite le client (recv + send + close), puis se termine avec `exit(0)`.
4. **Gestion des zombies** : un handler `SIGCHLD` appelle `waitpid(-1, NULL, WNOHANG)` pour récupérer tous les fils terminés sans bloquer le père, évitant ainsi l'accumulation de processus zombies.

**Résultat obtenu avec deux clients simultanés :**
```
[père 23705] Serveur écho concurrent en écoute sur le port 9000...
[fils 23710] Client : 127.0.0.1
[fils 23710] Message reçu : Client 1
[fils 23710] Connexion fermée.
[fils 23713] Client : 127.0.0.1
[fils 23713] Message reçu : Client 2
[fils 23713] Connexion fermée.
```
Chaque client est bien traité par un fils distinct (PIDs différents).

---

### Question 2 — Avantage d'un serveur concurrent

**Problème du serveur itératif :** si un client met du temps à envoyer son message (connexion lente, traitement long), tous les autres clients doivent attendre dans la file d'attente de `listen()`. Si le traitement d'un client prend 10 secondes, le 2e client attend 10 s, le 3e attend 20 s, etc.

**Avantage du serveur concurrent :** chaque client est traité dans son propre processus fils, indépendamment des autres. Le père reste immédiatement disponible pour accepter de nouvelles connexions. Plusieurs clients sont donc servis **en parallèle**, ce qui réduit considérablement le temps d'attente et permet de passer à l'échelle.

**En résumé :**

| Critère               | Serveur itératif    | Serveur concurrent (fork) |
|-----------------------|---------------------|---------------------------|
| Clients simultanés    | 1 à la fois         | Plusieurs en parallèle    |
| Complexité            | Simple              | Modérée                   |
| Risque de blocage     | Oui (1 client lent bloque tout) | Non |
| Processus zombies     | Sans objet          | À gérer avec SIGCHLD      |
| Usage mémoire         | Faible              | Plus élevé (1 processus par client) |
