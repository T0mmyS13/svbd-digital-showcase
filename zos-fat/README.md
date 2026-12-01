# ZOS FAT — Souborový systém nad jedním souborem

Konzolová aplikace v **C++17**, která implementuje zjednodušený perzistentní souborový systém typu FAT. Celý disk je uložen v jednom souboru, takže data zůstávají zachována i po ukončení programu.

## Hlavní technické vlastnosti

### 1. Rozložení disku
* **Hlavička (37 B):** Signatura, velikost disku, velikost a počet clusterů a adresy jednotlivých částí.
* **FAT1 a FAT2:** Dvě kopie alokační tabulky, jeden záznam má 4 B.
* **Datová oblast:** Clustery o velikosti 4096 B, kořenový adresář je v clusteru 0.
* **Velikost disku:** 1 až 2047 MB.

### 2. Soubory a adresáře
* **Jména 8.3:** Nejvýše 8 znaků jména a 3 znaky přípony.
* **Adresář:** Zabírá jeden cluster, tedy nejvýše 195 položek po 21 B.
* **Řetězce clusterů:** Soubor je uložen jako řetězec clusterů navázaných přes FAT, řetězec se před smazáním zkontroluje.

### 3. Defragmentace
Příkaz `defrag` uloží clustery souboru za sebe. Data zapíše do souvislého úseku, přesměruje položku adresáře a původní clustery uvolní:

```text
> info frag.txt
frag.txt - file - velikost: 14293B - 4,70,71,72
> defrag frag.txt
OK
> info frag.txt
frag.txt - file - velikost: 14293B - 74,75,76,77
```

## Architektura programu

* `Shell`: Příkazový řádek a jednotlivé příkazy.
* `Image`: Soubor s diskem, čtení a zápis clusterů, alokace řetězců.
* `FatTable`, `Description`: Alokační tabulka a hlavička disku.
* `Directory`, `DirectoryItem`: Obsah adresáře a jeho položky.
* `Path`, `Resolver`: Rozklad cesty a její vyhledání na disku.
* `BinaryIo`, `DiskSizeParser`: Binární čtení a zápis, velikost disku z příkazu.

## Jak program spustit

```bash
cmake -S . -B build
cmake --build build
./build/zos-fat disk.dat
```

Nový disk se vytvoří příkazem `format`, například `format 600MB`.

### Příkazy
* **Disk:** `format`, `defrag`, `info`
* **Soubory:** `cp`, `mv`, `rm`, `cat`
* **Adresáře:** `mkdir`, `rmdir`, `ls`, `cd`, `pwd`
* **Přenos z a do hostitele:** `incp`, `outcp`
* **Ostatní:** `load` (spustí příkazy ze souboru), `exit`

---
*Tento projekt byl vytvořen jako semestrální práce z předmětu Základy operačních systémů na Fakultě aplikovaných věd Západočeské univerzity.*
