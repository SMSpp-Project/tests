# RABaX: correzioni e verifica del 4 novembre 2026

## Esito verificato

Eseguiti **tutti i 29.107 input disponibili**, con l'obiettivo completo
`sum(C[a] * r[a] + XCost[a] * x[a])`, accuratezza assoluta e relativa `1e-6`.

| Esito della versione consegnata | Input |
| --- | ---: |
| Gap globale chiuso entro tolleranza, soluzione verificata | 28.089 |
| `kStopTime`, budget cooperativo di 2 secondi | 776 |
| Watchdog esterno di 10 secondi | 242 |
| Errori del solver, risultati incoerenti, incumbent invalidi rilevati | 0 |

**Restano 1.018 input aperti.** I timeout esterni non producono un certificato.
Il batch non dimostra che questi input siano risolti o inammissibili. Tutti i
28.865 incumbent acquisiti hanno superato i controlli indipendenti. Il massimo
gap relativo fra i casi chiusi è `9.999981534612426e-7`, senza azzerare il gap
pubblicato. La scansione ha impiegato circa 7 minuti e 25 secondi con 16
processi indipendenti; non è una misura del tempo CPU del solver.

Risultati per input e hash: [results.jsonl.gz](results.jsonl.gz).
Casi aperti con percorso, stato e bound disponibili: [open.tsv](open.tsv).
Riepilogo e configurazione: [summary.json](summary.json),
[metadata.json](metadata.json), [analysis.json](analysis.json).

## Percorsi ed evidenze iniziali

I percorsi Windows della richiesta corrispondono qui ai moduli sotto
`/home/filippo/smspp-project` e ai test in `tests/SingleFlowDCRBlock`.
Non sono presenti AGENTS.md applicabili nella gerarchia del workspace o nei
moduli. Le modifiche locali preesistenti, inclusa SFDCRTrace, sono conservate.

Gli input originali sono disponibili in
`SingleFlowDCRBlock/data/subsolver_comparison/subsolver_comparison`.
Sono presenti log originali e nohup.out. Non sono stati trovati
`controllo_subsolver_rabax.ipynb` e `analisi_subsolver_rabax`, neppure nel
contenuto elencato di `SingleFlowDCRTests.zip`: l'archivio contiene invece
`confronto_risultati.ipynb`. Non posso quindi verificare direttamente la
classificazione dei 151 intervalli disgiunti del notebook citato.
Dai log disponibili risultano effettivamente **1.190 stop e 606 lowP**.

Un problema ulteriore del replay era che `deserialize()` ignorava **XCost**:
i confronti archiviati riguardavano il solo costo delle rate. Il caricatore
ora ripristina i coefficienti di routing; serializzazione e copia R3 li
conservano. Anche il verificatore del costo include questi coefficienti.
I numeri degli archivi precedenti non vanno confrontati direttamente con
quelli dell'obiettivo PPH completo.

## Correttezza dei costi e dei certificati

I coefficienti originali restano distinti da quelli trasformati nell'oracolo.
Il costo di una soluzione viene ricalcolato dai coefficienti originali e dalle
sue X e R. RABaX controlla anche le chiusure locali e gli archi obbligatori.

Il modello usa routing **binario**, conservazione di un flusso unitario,
costi delle rate e ritardi non negativi, MTU e deadline positivi. La sola
conservazione ammette anche circolazioni: non ho assunto che ogni routing
ammissibile sia un cammino semplice.

Quando un ciclo negativo impedisce la ripotenzializzazione, l'oracolo usa
`q[a] = max(p[a], 0)`. Per `0 <= x[a] <= 1`:

```
sum(p[a]*x[a]) >= sum(q[a]*x[a]) + sum(min(p[a],0))
```

La correzione è quindi un LB valido per l'obiettivo originale. Gli archi già
chiusi possono essere esclusi dalla somma negativa perché hanno x=0.
Nel problema trasformato, eliminare circolazioni non aumenta costo o ritardo;
questo giustifica l'oracolo di cammino come rilassamento del routing binario.
La trasformazione tramite potenziali telescopizza per conservazione del flusso;
anche gli aumenti introdotti dal clamp numerico hanno una correzione prudente.

La correzione conservativa **non è invertibile** per ottenere un LB interno:
`internal_bound()` restituisce un bound ignoto nei casi con perdita, evitando
hint errati. Cutoff e certificati degli intervalli restano sulla scala
originale. La chiave dell'istanza conserva i coefficienti originali.

I replay hanno mostrato che anche il master Benders poteva sovrastimare.
Il suo valore non viene più pubblicato come certificato: il solver base usa
un rilassamento indipendente sull'intero dominio di r_min e RABaX raffina una
partizione che lo copre. Per un intervallo [a,b], imporre rate almeno a e
sostituire il burst con `burst*a/b` rilassa tutti i routing dell'intervallo.
Il minimo dei LB delle foglie copre l'intero dominio.

Gli archi obbligatori migliorano questi LB tramite una penalizzazione
Lagrangiana: si sottrae sull'arco un premio non superiore a `q[a]+C[a]*a` e
si aggiunge il premio come costante. Per rate >=a i costi d'arco restano non
negativi, preservando la validità dell'oracolo anche in presenza di cicli.

NaN e sentinelle sono gestiti senza promuoverli a certificati finiti. Le
contraddizioni LB > UB oltre tolleranza causano errore, non chiusura o clamp.
I log mantengono i LB calcolati. Anche BranchAndXSolver conserva il bound delle
foglie effettivamente chiuse: `kOK` entro tolleranza non sostituisce il LB con
l'incumbent. Il riuso di una risposta già conclusa conserva lo stesso gap.

## Branching, rate e raffinamento

Il branching sulle due uscite alla prima divergenza resta disponibile sui
**grafi aciclici**, senza obblighi preesistenti. In quel caso un flusso binario
unitario non può usare entrambe le uscite: i figli coprono il padre.

Negli altri casi il fallback divide un arco libero in **x[a]=0 / x[a]=1**.
Il secondo figlio registra un obbligo effettivo, verificato su ogni candidato
e nel problema terminale; non riapre semplicemente l'arco. I figli sono
disgiunti, coprono il padre e ciascuno fissa almeno una variabile libera.

Quando il routing è fissato, anche se include circolazioni, resta un problema
convesso sulle rate. Il solver usa un moltiplicatore per il ritardo, minimizza
le rate separatamente e risolve la variabile t=min(r) con bisezione. Una
minorazione tangente corregge il valore duale anche prima della convergenza.
Una soluzione viene accettata solo dopo i controlli di ammissibilità; se il
gap residuo non si chiude, resta uno stato inconclusivo.

La stessa procedura rifinisce le rate dei candidati prima dei controlli LB/UB.
Questo elimina candidati dell'oracolo con rate lievemente insufficienti,
senza aumentare tolleranze. **Il duale locale di un routing rifinito non viene
mai promosso a LB globale del nodo.**

| Parametro | Default | Significato |
| --- | ---: | --- |
| `intRefineSplits` | 200 | Bisezioni massime per tranche; 0 disabilita le bisezioni |
| `dblRefineTime` | 1 | Secondi per tranche fra chiamate all'oracolo; 0 senza limite |
| `intRefineStall` | 16 | Split consecutivi senza progresso prima del fallback; 0 disattiva il test |
| `intRoutingFallback` | 1 | Branching binario completo; 0 conserva uno stop se manca una coppia utilizzabile |

Lo screening iniziale usa al massimo 16 split, estendibili di otto se è vicino
al cutoff e sta migliorando. La partizione sopravvive a tranche successive
sullo stesso nodo; notifiche del modello, applicazione e undo dei Change la
invalidano. Un compute può comprendere screening e tranche di fallback.
Il limite temporale non interrompe una singola chiamata all'oracolo.

La verifica riguarda i dati finiti disponibili. Per capacità infinite il
problema terminale può restare inconclusivo; non è garantita la chiusura di
questa estensione del modello. La ricerca binaria può essere esponenziale.

## Risultati parziali e percorsi paralleli

Su kStopTime, kStopIter e kLowPrecision il driver acquisisce bound e soluzioni
prima di propagare lo stop. Non interroga solver in stato di errore.
Il nodo interrotto contribuisce al bound globale, inclusa la radice eager.
La riduzione parallela acquisisce anche i risultati dei solver successivi al
primo stop. I cutoff vengono controllati dopo l'acquisizione dei risultati.

La frontiera seriale può essere conservata con intReoptimize; gli stati
irrisolti restano nella frontiera per la ripresa. Nel DFS parallelo il forest
non viene conservato fra compute: la ripresa ricomincia la ricerca, con un
bound globale conservativo. I ritorni anticipati dei worker ripristinano i
Change e liberano i rami non visitati.

## Confronto prima/dopo sullo stesso obiettivo

Ho ricompilato l'algoritmo iniziale con il caricatore XCost corretto e con
build Release, separandolo dalla versione consegnata. I sorgenti iniziali
rilevanti sono in [before](before); i valori completi sono in
[cases.json](cases.json).

| Input | Algoritmo iniziale LB / UB | Versione finale LB / UB |
| --- | --- | --- |
| giul39_1, iter2_call73 | 10958,263593 / 10958,263593 | 10958,261384 / 10958,271369 |
| sun_10, iter0_call68 | 52401,880744 / 52401,880744 | 48456,216902 / 48456,264446 |
| giul39_3, iter0_call11 | 63499,568165 / 63499,568165 | 63499,772410 / 63499,794392 |

Su sun_10 la soluzione ammissibile finale di costo 48456,264446 falsifica da
sola il vecchio LB 52401,880744: non serve assumere corretto Gurobi.
Su giul39_1, con XCost ripristinato, il vecchio algoritmo era già entro la
precisione richiesta: la versione nuova non ha un incumbent migliore, ma
espone il gap effettivamente certificato. I risultati legacy senza XCost erano
12989,946195 per giul39_1 e 52401,880744 per sun_10.

Le soluzioni Gurobi sono state controllate separatamente con bilanci, integrità
binaria, capacità, rate, formula del ritardo e costo originale, a tolleranza
di fattibilità 1e-5. I costi verificati sono circa 10958,263593 e 48456,232401.
I relativi log sono in [logs](logs); il checker indipendente è salvato in
[metadata/gurobi_independent_check.cpp](metadata/gurobi_independent_check.cpp).

Tempi indicativi sullo stesso replay Release: giul39_1 passa da circa 0,003 a
0,009 secondi; sun_10 da circa 0,009 secondi con certificato errato a 0,054
secondi con gap valido. Questi due casi non costituiscono un benchmark di
prestazioni dell'intera batteria.

## Test e riproduzione

Entrambe le suite SingleFlowDCRBlock_unit_test e BranchAndXSolver_unit_test
passano nella build isolata e in quella ordinaria. I nuovi controlli coprono:

- costi negativi e circolazioni, confrontando ogni nodo con enumerazione
  indipendente; 16 ulteriori grafi con coefficienti casuali;
- copertura/progresso del fallback, undo, fattibilità e costo originale;
- routing fissato con ottimo delle rate noto analiticamente;
- tranche successive, invalidazione dopo modifica e round trip XCost;
- risultati parziali, incumbent e bound alla radice, ripresa eager/lazy,
  minimizzazione/massimizzazione e radice del DFS parallelo;
- acquisizione di più risultati parziali in parallelo;
- NaN, infiniti, certificati contraddittori e chiusura numerica con gap esposto.

Il caso reale sun_10 è stato provato anche con due worker, budget brevi e
ricerca completa: [parallel-cases.json](parallel-cases.json).

Comandi opzionali del controllo Gurobi: [commands-gurobi.sh](commands-gurobi.sh).

Comandi di build, test, due replay e scansione completa:
[commands.sh](commands.sh), da eseguire dalla radice del workspace.
La configurazione mantiene `intMaxCuts=0` della batteria originale, che
significa **nessun limite ai nuovi tagli**. Le tolleranze non sono allargate.
Il runner completo è riprendibile e verifica hash di eseguibile, librerie e
configurazione; un cambiamento di versione richiede una nuova directory.

Versioni: GCC 13.3.0, CMake 3.28.3, build Release; commit dei moduli, hash dei
sorgenti e percorsi effettivi in [metadata/versions.json](metadata/versions.json).
Gli hash dei binari della scansione sono in [metadata.json](metadata.json).
I file CMake salvati in metadata documentano le build isolate usate per
separare confronto iniziale, verifica finale e scansioni in corso.

## Casi ancora aperti e limiti del confronto

[open.tsv](open.tsv) elenca esattamente i 776 stop per budget e i 242 watchdog.
I primi conservano risultati parziali validi; per i secondi non sono stati
acquisiti certificati. Servono ulteriori budget o interventi sulle chiamate
all'oracolo per determinarne chiusura e prestazioni, non tolleranze più larghe.

Per corrispondenza di percorso, dei vecchi 1.190 stop ora 914 sono chiusi,
229 raggiungono il budget e 47 il watchdog. Dei 606 lowP, 119 sono chiusi,
444 raggiungono il budget e 43 il watchdog. È un confronto descrittivo:
il vecchio replay ometteva XCost e non aveva questo budget per istanza.
Non è una misura omogenea di regressione o accelerazione.

Non dichiaro risolti tutti i casi, né verificati i 151 casi esatti del notebook
mancante. Gli input del batch sono tutti presenti: per ricostruire quella
specifica analisi mancano il notebook aggiornato e i suoi risultati, non gli
input dei replay.

Nota di versione: dopo la scansione sono stati completati due controlli che
non modificano i bound o le decisioni del replay con fallback=1: lo stop
corretto quando il fallback è esplicitamente disabilitato e la rimozione di
un hint di bound dai probe dei cammini (usato solo nella diagnostica del
master). Entrambi sono verificati nella suite finale. La sorgente esatta della
scansione e il delta successivo sono conservati in metadata; metadata.json
identifica i binari effettivamente usati, senza sostituirli con hash nuovi.
