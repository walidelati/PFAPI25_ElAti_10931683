# Movhex – percorsi minimi su mappa esagonale (C)

Prova finale di **Algoritmi e Strutture Dati** al Politecnico di Milano (A.A. 2024/2025), valutata **27/30**.

Il programma gestisce una mappa di celle esagonali, ognuna con un costo di attraversamento, e delle "rotte aeree" che collegano celle lontane. Riceve comandi da standard input e calcola in tempo reale il percorso più economico tra due celle, mentre costi e rotte cambiano durante l'esecuzione.

## Comandi

| Comando | Cosa fa |
|---|---|
| `init <colonne> <righe>` | crea la mappa |
| `change_cost <x> <y> <v> <raggio>` | modifica i costi delle celle entro un raggio |
| `toggle_air_route <x1> <y1> <x2> <y2>` | aggiunge o rimuove una rotta aerea |
| `travel_cost <xp> <yp> <xd> <yd>` | stampa il costo minimo del viaggio (o -1) |

## Scelte implementative

- **Dijkstra con heap binario** (min-heap scritto da zero) per il calcolo dei percorsi minimi.
- **Vicini precalcolati** per ogni cella, per non ricalcolare la geometria esagonale a ogni query.
- **Marcatori a "token"** al posto del reset degli array: ogni nuova ricerca incrementa un contatore invece di azzerare la memoria, così il costo di inizializzazione non dipende dalla dimensione della mappa.
- **Gestione manuale della memoria** (`malloc`/`realloc`) con controlli sull'overflow.

## Compilazione ed esecuzione

```bash
gcc -O2 -Wall -o movhex main.c
./movhex < test_pubblici_copia/example.txt
```

La cartella `test_pubblici_copia/` contiene i test pubblici del corso (input e output attesi), compresi test di carico.
