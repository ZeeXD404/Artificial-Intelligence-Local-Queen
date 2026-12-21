# SplitBrain Edge AI — Local On-Device Non-Transformer Cortical Brain

Catatan riset, audit sistem, keputusan arsitektur, hasil eksperimen laboratorium, dan log perubahan berkelanjutan untuk target utama: **AI non-Transformer buatan sendiri yang hidup 100% lokal di perangkat hemat daya (HP/edge)**.

---

## 1. Tujuan Utama & Koreksi Arah (`LIVEBR06`)

- **Target Inti**: Sistem AI **non-Transformer**, dibangun dari prinsip biologis/matematika/informatika, berjalan **100% lokal / offline di HP** dengan konsumsi CPU, RAM, dan baterai kecil.
- **Keputusan Pivot (`2026-12-19`)**: Seluruh modul dan eksperimen **"hidup di internet" / HTTP Wikipedia / tab `Internet Life` telah dibuang total** agar riset kembali fokus penuh ke kecerdasan lokal on-device.
- **Status Realistis Saat Ini**: `LIVEBR06` adalah inti kortikal biologis yang sangat ringan (`251 KB` binary, `~0.85 ms/tick`), membuktikan prinsip *predictive coding*, *sparse coding*, *active inference*, *neuromodulation*, *working memory*, dan *structural plasticity*. Namun secara jujur, ia **masih jauh di bawah kemampuan bahasa, penalaran multi-langkah, dan pengetahuan umum model frontier**.

---

## 2. Arsitektur Aktif Saat Ini (`LIVEBR06` — 100% Lokal)

- **`engine/splitbrain.cpp` (`LIVEBR06`, binary `251 KB`, zero outbound network)**:
  - **64-Kanal Multimodal (`PhysicsWorld`)**: Vision 8-ray (dengan uji *vision occlusion*), proprioception & interoception (`energy`, `hunger`, `integrity`, `pain`), olfaction chemical plumes, acoustic vibrations, tactile whiskers, looming, dan bilateral gradients.
  - **Thousand-Brains 3-Column Predictive Coding**: `W_vis`, `W_olf`, `W_acu` menuju `192` neuron `L4/Z1` (*k-WTA* `k=22`).
  - **Sirkuit Subkortikal (`bioCircuits`)**:
    - **Cerebellar Granule-Purkinje Forward Predictor** (`GRAN_DIM=128, GRAN_K=12`): memprediksi konsekuensi gerak diri sendiri (*efference-copy reafference cancellation*).
    - **Thalamic Reticular Nucleus (TRN)**: gerbang inhibisi atensi per-kanal (`trn_gate[64]`).
    - **Amygdala Fast Circuit**: jalur cepat ancaman (`W_amyg[64]`), dibatasi ke kanal body-invariant `32..63` agar aman saat visual tertutup.
  - **Krotov-DrDAM Random-Feature World Model** (`H_DIM=384, H_K=14, RF_IN=8`): simulasi *Active Inference Expected Free Energy* (`G(π)`).
  - **Memori Kerja & Pengikat Simbol**:
    - **Unitary Complex FHRR (`VSA_D=128`) + Ramsauer Hopfield Clean-Up**.
    - **7-Slot Lisman-Jensen Theta-Gamma PBWM Working Memory**.
    - **Zero-Wordlist Cross-Situational Symbol Acquisition** dengan deteksi negasi berbasis konflik valensi (`MAX_SYMS=2048`).
    - **Sparse Adjacency Graph** (`seq_out`, `causal_out`, top-24 edges per node) menggantikan matriks padat $O(N^2)$.
  - **Konsolidasi Tidur (SWR)**: **Hippocampal Replay + Tononi-Cirelli Synaptic Homeostasis (SHY)** (`0.996` global downscaling) + **SET Structural Plasticity** (pruning & regrowth sinaps lemah).
  - **Persistensi Biner Lokal**: `living_brain.bin` (`magic: LIVEBR06`).
- **`server.ts`**:
  - Server Express lokal murni (port `3000`) sebagai jembatan stdin/stdout JSON-lines ke proses C++ persisten. **Nol panggilan HTTP keluar.**
- **Frontend (`src/`)**:
  - 4 tab fokus lokal: **`Live Umwelt`**, **`Cortical Field`** (termasuk panel `Subcortical Circuits`), **`Symbol Grounding`**, dan **`Lab Protocol`**.

---

## 3. Ringkasan Celah Nyata Menuju AI Lokal HP yang Kuat (Non-Transformer)

Untuk bergerak naik dari agen sensorimotor-simbolik mini menuju kecerdasan lokal HP yang benar-benar cerdas (tanpa Transformer):
1. **Memori Sekuens & Konteks Panjang $O(1)$ per Token**: Perlu arsitektur rekuren kontinu / State-Space (`linear RNN / SSM / Liquid Time-Constant / gated delta rule`) agar mampu memproses kalimat & wacana panjang dalam memori tetap.
2. **Kapasitas Memori Asosiatif Besar Hemat RAM**: Terapkan kuantisasi `INT8`/`INT4` dan *Product-Key Memory* lokal (hasil lab `R25`: `30,000` konsep dalam `7.96 MB` RAM, `51 µs/query`) untuk engram pengetahuan & pengalaman lokal di HP.
3. **Belajar Simbol + Sintaksis Rekursif Lebih Dalam**: Memperluas dari klausa pendek `(objek, lokasi, negasi)` ke komposisi berjenjang multi-klausa tanpa aturan hardcoded.
4. **Target Eksekusi Mobile Asli**: Porting inti C++ bebas dependensi berat dari AVX2 ke **ARM NEON / Android NDK / WebAssembly** dengan profil RAM/baterai ketat.

---

## 4. Log Eksperimen & Perubahan Berkelanjutan

- **[2026-12-19] Audit Menyeluruh & Riset `R25`**:
  - Perbaikan scoping negasi di `experience_symbol_stream` (`prev_is_op && head.usage >= 1.0`).
  - Benchmark lokal skalabilitas PKM + INT8:
    - `N = 1,000`: `0.34 MB RAM`, `21 µs/query`, `99.5% Noisy@3`.
    - `N = 10,000`: `2.79 MB RAM`, `27 µs/query`, `95.5% Clean@1 / 100% Exact@1`.
    - `N = 30,000`: `7.96 MB RAM`, `51 µs/query`, `96.5% Clean@1 / 100% Exact@1`.
  - Ablasi sirkuit biologis (3-seed embodied benchmark):
    - `Baseline_LIVEBR04`: P1 `Food=29.0, Haz=52.3, Wall=71.0` | P2 `Inv Food=8.7` | P3 `Blind Food=4.7` | `MSE=0.00314`.
    - `+TRN + Cerebellum + Amygdala (NE-gated) + Tononi SHY`: P1 `Food=40.0 (+38%), Wall=40.7 (-43%)` | P2 `Inv Food=11.3` | `MSE=0.00283`.
    - `Only TRN + Cerebellum + SHY`: P2 `Inv Food=13.3 (+53%)` | P3 `Blind Food=5.3` | `MSE=0.00228 (-27%)`.
- **[2026-12-19] Pembersihan Total Modul Internet → `LIVEBR06` (Fokus Lokal HP)**:
  - Menghapus seluruh `WebConceptGraph`, `perceive_internet`, `json_get_links`, command `internet_perceive`, `fetchLiveWebPage`, `/api/internet/*`, dan `src/components/InternetUmweltView.tsx`.
  - Menyimpan seluruh peningkatan lokal yang bermanfaat untuk efisiensi on-device (`Cerebellum`, `TRN`, `Amygdala` kanal `32..63`, `Tononi SHY/SET`, sparse edges, `MAX_SYMS=2048`).
  - Menambahkan pengukuran `avgTickUs` pada `--lab`.
  - Hasil `--lab` `LIVEBR06` (2000 ticks): **`avgTickUs = 847.7 µs`**, **`binary = 251 KB`**, `good=6, bad=12, walls=13, predMse=0.00203, cbMse=0.02202`, dan **`0` referensi internet tersisa** di `engine/`, `server.ts`, maupun `src/`.
- **[2026-12-19] Riset `R26` & Terobosan `LIVEBR07` (Anggaran `< 90 MB`, 100% Lokal Non-Transformer)**:
  - **Eksperimen Lab `R26` (sebelum integrasi)**:
    - *Sparse Delta Memory / Gated DeltaNet* (Yang et al., ICLR 2025; SDM 2026): pada `L=256`, matriks tunggal Linear `73.5%` (Ovw `41.3%`), Delta `28.9%`, GatedDelta `24.1%`, sedangkan **`SparseDelta16: 99.961% (Ovw 100%)`**. Diperbesar ke **`SDM-256` (`4.00 MB`)**: **`100.00% Recall@1` & `100.00% Overwrite` hingga `L=2048` token**.
    - *3-Timescale `e-prop`* (Bellec et al., *Nature Comms* 2020, 5-seed): `Delay=10`: `77.7% -> 95.3%` | `Delay=25`: `51.3% -> 88.7%` | `Delay=45`: `52.0% -> 81.0%` | `Delay=70`: `50.3% -> 72.0%`.
    - *U-Trap Planning*: `Depth=3 Beam=6` gagal (osilasi 80 langkah) vs `Depth=10 Beam=20` berhasil (16 langkah, 1 hazard).
    - *Recursive Depth-Permuted FHRR (`VSA_D=256`)*: `Depth 6 Exact Unbind = 6/6 (100%)`.
  - **Integrasi `LIVEBR07` ke `engine/splitbrain.cpp`, `server.ts`, & UI (`Reasoning & Memory` tab)**:
    - Skalasi kapasitas nyata (`< 90 MB`): `Z1_DIM=320 (K=28)`, `Z2_DIM=48`, `H_DIM=768 (K=20)`, `GRAN_DIM=256 (K=16)`, `VSA_D=256`, `hippo_cap=1024`, `MAX_SYMS=4096`.
    - Integrasi **`SparseDeltaMemory` (`SDM-256`, `4.00 MB`, $O(1)$ per token)** + uji mandiri `sdm_test`.
    - Integrasi **3-Timescale `e-prop`** (`decay 0.80 / 0.95 / 0.985`, bobot `0.50 / 0.35 / 0.15`) di `step_tick`.
    - Upgrade `select_action` ke **Depth-4 Beam Lookahead Tree (`beam=4`)** dengan pemangkasan cabang bahaya (*hazard pruning*) & `thread_local` reuse (`avgTickUs=7.60 ms` vs budget `40 ms` @ 25 Hz).
    - Integrasi **`DeliberativeReasoner` (System-2)** lokal (nol aturan hardcoded): graf aturan kausal/deduktif, fakta polaritas, resolusi anafora (`itu`/`tadi`/`it`/`that`), deteksi siklus, pemangkasan kontradiksi, dan *backtracking* melalui `POST /api/brain/reason`.
    - Binary magic dinaikkan ke **`LIVEBR07`** (persistensi penuh `SDM-256`, `e-prop` med/slow, aturan, dan fakta).
  - **Hasil Terukur `LIVEBR07` (Live HTTP + `--lab`)**:
    - Ukuran: binary **`345 KB`**, RAM aktif **`7.39 MB`**, file state **`7.7 MB`** (`living_brain.bin` — jauh di bawah batas `90 MB`).
    - `--lab` (2000 ticks, vs `LIVEBR06`): `good: 6 -> 16 (+167%)`, `bad: 12 -> 8 (-33%)`, `cbMse: 0.02202 -> 0.01727 (-21.6%)`, `predMse: 0.00223`, `avgTickUs: 7601.32 µs`.
    - Perbandingan cepat `PLAN_BEAM=3` vs `4`: `beam=3` (`6152 µs`, `good=10, bad=17, walls=49`) kalah jauh dari `beam=4` (`7601 µs`, `good=16, bad=8, walls=36`), sehingga `beam=4` dipertahankan.
    - Uji live `SDM-256` (`items=2048`): **`Recall@1 = 100.00%`**, **`Overwrite = 100.00%`**, **`3.70 µs/token`** (`4.00 MB`).
    - Uji live penalaran: anafora `itu -> terpeleset` berhasil; kueri `hujan -> jatuh` **`entailed=true, depth=3, backtracks=1, conf=0.7524, path=[hujan -> licin -> terpeleset -> jatuh]`** (berhasil melewati cabang buntu `buntu_1`); kueri kontradiksi `hujan -> aman` **`entailed=false, contradicted=true, backtracks=2`**.
    - Verifikasi isolasi lokal: `POST /api/internet/step -> 404`.
  - **Evaluasi Jujur vs Model Frontier ("Astra")**:
    - **Yang sudah benar-benar tercapai**: memori asosiatif $O(1)$ skala panjang sempurna (`100%` @ `L=2048`, `4 MB`), kredit temporal tertunda jauh lebih kuat (`e-prop` 3-skala), perencanaan lookahead pohon beam (`+167%` makanan, `-33%` bahaya), pengikatan FHRR rekursif hingga kedalaman 6, serta penalaran multi-hop dengan anafora & deteksi kontradiksi — semuanya **100% lokal, `< 8 MB`, tanpa Transformer**.
    - **Yang masih belum setara Astra**: pengetahuan dunia umum yang luas (butuh bank konsep/engram terkuantisasi lokal seperti PKM `65k–500k` konsep yang diajarkan dari pengalaman/dokumen offline) serta kefasihan sintesis bahasa bebas multi-paragraf alami tanpa LLM.
- **[2026-12-19] Riset `R27` & Pelipatgandaan + Hardening → `LIVEBR08` (68.518 Neuron, 13,62M Sinaps, `32,17 MB`)**:
  - **Eksperimen Lab `R27` (sebelum integrasi)**:
    - *Precision × Capacity Frontier (`D=128`, 4.096 neuron)*:
      - `FP64`: `4,00 MB`, `Cap@4MB=4.096`, `Clean=100%`, `Noisy25%=98,29%`, `516,77 µs/q`.
      - `FP32`: `2,00 MB`, `Cap@4MB=8.192`, `Clean=100%`, `Noisy25%=98,29%`, `535,72 µs/q`.
      - **`INT8_row`**: **`0,52 MB` (7,7× lebih kecil)**, **`Cap@4MB=31.775`**, **`Clean=100%`**, **`Noisy25%=98,41%`**, **`72,74 µs/q` (7,1× lebih cepat)**.
      - `Ternary2b`: `0,12 MB`, `Cap@4MB=131.072`, `Clean=100%`, `Noisy25%=98,41%`, `2746,14 µs/q` (butuh LUT AVX2/NEON agar cepat).
    - *Active Dendrites (`B=4` cabang NMDA) vs Point Neurons (3-seed continual learning Task A→B→C→D→A)*:
      - `PointNeuron`: avg forgetting **`0,4755`**.
      - **`ActiveDendrites (B=4)`**: avg forgetting **`0,0737` (-84,5% lupa katastrofik!)**.
    - *ALIF Adaptive Threshold vs Fixed Rate (`N=256`, aliran timpang 70/20/10)*:
      - `DeadNeurons`: `174/256 (68,0%)` → **`159/256 (62,1%)`**; `NormEntropy`: `0,703` → **`0,743`**; `RareC_vs_A_Overlap`: `0,230` → **`0,206`**.
    - *Scaled SDM (`L=4096`)*: `SDM-256 (4 MB): 99,98%` | `SDM-512 (8 MB): 100,00% (4,75 µs)` | **`SDM-1024 (16 MB, rank 65.536): 100,00% Recall & Overwrite (4,29 µs)`**.
    - *INT8 Microcolumn Cortex (`512 × 128 = 65.536` neuron, `8,38 MB`, `30.000` pola)*: `probe=16` → `Clean@1=98,40%`, `Noisy@1=85,10%`, `Query=29,27 µs`.
  - **Integrasi & Hardening `LIVEBR08` (`engine/splitbrain.cpp`, `server.ts`, `ReasoningLabView.tsx`, `CorticalFieldView.tsx`)**:
    - Neuron korteks inti naik **`1.526` → `2.982`** (`Z1=512, K=40` + **ALIF**; `Z2=96`; `H=1536, K=28` + **4-Branch Active Dendrites**; `GRAN=512, K=24`; `VSA_D=512`; `MAP=16×16=256`; `hippo_cap=1536`; `MAX_SYMS=8192`).
    - Penambahan **`Int8MicroCortex` (`65.536` neuron INT8 nyata, `8,45M` sinaps dalam `8,38 MB`)** yang menerima engram otomatis dari pengalaman ber-salience tinggi (`sal > 0,28`) dan dapat diuji live lewat `op: "microcortex_test"`.
    - Upgrade **`SDM-256` → `SDM-1024` (`16,00 MB`, `4,19M` sinaps delta)**.
    - **Hardening**: sanitasi `safe_finite()` anti NaN/Inf pada neuromodulator & error, **atomic save (`.tmp` → `rename()`)**, serta validasi batas buffer ketat pada `load()`.
  - **Hasil Terukur `LIVEBR08` (Live HTTP + `--lab`)**:
    - Total **68.518 neuron nyata** & **13.622.336 sinaps nyata** (`+45×` neuron & `+9,8×` sinaps dari `LIVEBR07`), binary **`362 KB`**, RAM aktif **`32,17 MB`**, file `living_brain.bin` **`33 MB`** (baru **35,7%** dari anggaran `90 MB`).
    - `--lab` (2000 ticks): `good` meningkat konsisten (`6 -> 16 -> 20`), `bad=11`, `cbMse` turun konsisten (`0,02202 -> 0,01727 -> 0,01645`), `avgTickUs = 15.218,8 µs` (`15,22 ms/tick`, masih `2,6×` lebih cepat dari batas `40 ms` / 25 Hz).
    - Live `SDM-1024 (2048 item)`: **`Recall@1 = 100,00%`, `Overwrite = 100,00%`, `4,09 µs/write`**.
    - Live `INT8 Microcortex (10.000 pola, probe=16)`: **`Clean@1 = 100,00%`, `Noisy@1 = 92,90%`, `21,80 µs/query`**.
    - Live penalaran 3-hop + anafora (`panas -> uap -> itu -> awan -> hujan`): **`entailed=true, depth=3, conf=0,7866`**.
    - Catatan jujur: tetap belum setara 86 miliar neuron biologis maupun LLM frontier dalam pengetahuan dunia bebas dan kefasihan bahasa multi-paragraf alami, tetapi kini memiliki fondasi memori, plastisitas tanpa lupa katastrofik, dan kepadatan sinaps lokal yang jauh lebih kuat dan tahan banting.
- **[2026-12-19] Riset `R28` & Integrasi Closed-Loop Penuh → `LIVEBR09` (199.590 Neuron, 30,47M Sinaps, `37,05 MB`)**:
  - **Eksperimen Lab `R28` (sebelum integrasi)**:
    - *2-Bit Ternary Bitplane (`131.072` neuron, `D=128`, `30.000` pola, `4,16 MB`)*:
      - `Ternary_Naive` (unpack): `1.434,80 µs/query`, `Clean@1=100,00%`, `Noisy@1=60,30%`.
      - **`Ternary_Bitplane` (`uint64_t` POPCOUNT, `thr=0,5·E[|x|]`, `kp=32`)**: **`27,10 µs/query` (`53×` lebih cepat!)**, **`Clean@1=100,00%`**, **`Noisy@1=81,40%`** (bahkan mengalahkan `FloatRerank` `81,30%` @ `230,71 µs`).
    - *U-Trap Planning dengan/tanpa Inhibition-of-Return (IOR)*:
      - Tanpa IOR: `Fixed_D4_B4` maupun `Adaptive_D4->D10B20` gagal (`80` langkah, macet di `(5,6)`).
      - Dengan IOR: `Fixed_D4B4+IOR` lolos (`53` langkah) | **`Adaptive_D10B20+IOR`** lolos (**`51` langkah, hanya `14` eskalasi**).
  - **Integrasi `LIVEBR09` (seluruh terobosan kini closed-loop & terhubung aktif)**:
    - **Closed-loop `Int8MicroCortex` (`65.536` neuron, `8,45M` sinaps, `8,44 MB`)**: ditambah `val_tag` (`64 KB`), kernel SIMD portabel (`AVX2` / `ARM NEON` / scalar), kini **di-query setiap tick** sebelum aksi dan memengaruhi bias keputusan ketika `sim > 0,65`.
    - **Closed-loop `TernaryCortexBank` (`131.072` neuron 2-bit, `16,84M` sinaps, `4,27 MB`)**: bit-sliced `POPCOUNT` portabel + `val_tag` (`128 KB`), ditulis & di-query setiap tick untuk familiaritas/valensi episodik jangka panjang + endpoint uji `op: "ternary_test"`.
    - **Closed-loop `SDM-1024` (`16,00 MB`)**: ditambah `recall_label()`, kini **di-query otomatis setiap tick** (prediksi event aksi) **dan di dalam `DeliberativeReasoner::query()`** untuk memverifikasi fakta simbolik (`sdmChecked`, `sdmConfirmed`, `sdmSim`).
    - **Adaptive Deep U-Trap Planner + IOR**: normal `D=4, B=4`, otomatis eskalasi ke **`D=10, B=20`** + penalti kunjungan `place_visits` saat stagnan/terjebak (`disp < 0,045`, `wall_streak >= 3`, atau `visits >= 4,0`).
    - **Portabilitas SIMD & Hardening**: lapisan abstraksi `AVX2` / `ARM NEON` / `PORTABLE_SCALAR` (terverifikasi lolos kompilasi `-mavx2 -mfma` **maupun** `-mno-avx2`, masing-masing `394 KB`), serta **`fnv1a_update` resmi diaktifkan menjadi footer checksum FNV-1a 64-bit** pada seluruh payload `living_brain.bin` (magic **`LIVEBR09`**, simpan atomik `.tmp → rename`).
  - **Hasil Terukur `LIVEBR09` (Live HTTP + `--lab`)**:
    - Total **199.590 neuron nyata** (`2.982` inti + `65.536` INT8 + `131.072` Ternary) & **30.465.088 sinaps nyata** (`+2,9×` neuron dari `LIVEBR08`, `+130,8×` dari `LIVEBR07`), binary **`394 KB`**, RAM aktif **`37,05 MB`**, file `living_brain.bin` **`38 MB`** (**41,2%** dari batas `90 MB`).
    - Kalibrasi `--lab` (2000 ticks):
      - Draf awal (ambang terlalu agresif): `good=9, bad=28, walls=33, avgTickUs=37,30 ms`.
      - **Setelah kalibrasi ambang eskalasi & keyakinan memori**: **`good: 6 -> 16 -> 20 -> 42 (+110%)`**, **`walls: 57 -> 19 (-66,7%)`**, `bad=39` (trade-off eksplorasi lebih agresif; `good/walls = 2,21` vs `0,35`), `cbMse=0,0233`, `avgTickUs = 26,62 ms/tick` (masih di bawah batas `40 ms` / 25 Hz).
    - Bukti closed-loop live (`ticks=149`): `mcQ=148 (mcW=33)`, `tcQ=148 (tcW=56)`, `sdmQ=148 (sdmW=8, pred="nutrient")`, `escalations=57`.
    - Live `Int8MicroCortex (10.000 pola, probe=16, AVX2)`: **`Clean@1=100,00%, Noisy@1=92,90%, 12,17 µs/query`** (`1,8×` lebih cepat dari `LIVEBR08` `21,8 µs`!).
    - Live `TernaryCortexBank (15.000 pola, probe=32, POPCOUNT)`: **`Clean@1=100,00%, Noisy@1=92,10%, 5,60 µs/write, 26,57 µs/query`** dalam **`4,27 MB`**.
    - Live `SDM-1024 (2048 item)`: **`Recall@1=100,00%, Overwrite=100,00%, 4,34 µs/write`**.
    - Live System-2 + SDM cross-check (`hujan -> jatuh`): **`entailed=true, depth=2, conf=0,855, sdmChecked=2, sdmConfirmed=2, sdmSim=1,00`**.
    - Catatan jujur: tetap belum setara 86 miliar neuron biologis maupun LLM frontier dalam wawasan bebas dan bahasa multi-paragraf alami; langkah berikutnya bila ingin melangkah lebih jauh adalah pengajaran korpus/pengetahuan offline ke bank memori terkuantisasi (masih tersisa `~52 MB` ruang RAM/disk) serta kompilasi uji langsung di Android NDK (`ARM NEON`).
- **[2026-12-19] Riset `R29` & Integrasi Penuh Seluruh Sisa Terobosan `R25–R27` → `LIVEBR10` (265.126 Neuron, 38,92M Sinaps, `41,38 MB`)**:
  - **Eksperimen Lab `R29` (sebelum integrasi)**:
    - *Sekuensial `O(1)` (`GatedSSM_LTC` vs `SelectiveSSM` energy-selective, `H=64, IN=16, 12,5 KB`)*:
      - `GatedSSM_LTC` polos (LMS tanpa normalisasi, tanpa selektivitas energi): `L=32: 41,25% | L=64: 36,25% | L=128: 18,75% | L=256: 30,00% | L=512: 25,00%` (`2,76 µs/tok`).
      - **`SelectiveSSM` ($\alpha_i = \text{decay\_base}_i^{\text{sel}}$ + NLMS readout)**: **`L=32: 100,00% (2,31 µs/tok) | L=64: 100,00% (2,30 µs) | L=128: 100,00% (2,32 µs) | L=256: 100,00% (2,41 µs) | L=512: 100,00% (2,31 µs)`**.
    - *Bank Pengetahuan `INT4_Packed` (`65.536` neuron × `128` dim, 2 bobot/byte, `4,35 MB`)*:
      - `Stored=19.953 | Write=10,79 µs | Query=27,42 µs | Clean@1=99,90% | Noisy@1=87,90%`.
  - **Ablasi 3-Mode `Amygdala` (`--lab <0|1|2>`, 2000 ticks, pada `LIVEBR10`)**:
    | Mode Amygdala | `avgTickUs` | `good` | `bad` | `walls` | `escalations` | `predMse` | `cbMse` |
    | --- | ---: | ---: | ---: | ---: | ---: | ---: | ---: |
    | `0` (OFF) | `25.605,1 µs` | `26` | `43` | `58` | `1.146` | `0,002317` | `0,011947` |
    | **`1` (NE-gated, `NE > 0,38`, default)** | **`24.998,6 µs`** | **`26`** | **`34`** | `75` | **`1.015`** | **`0,001820`** | **`0,013230`** |
    | `2` (Always-on) | `27.195,8 µs` | `19` | `25` | **`38`** | `1.318` | `0,004402` | `0,036231` |
    - *Temuan*: `NE-gated` (`mode 1`) mengalahkan `always-on` pada hampir semua metrik prediksi & efisiensi (`good: 19 → 26`, `predMse -59%`, `cbMse -63%`, `avgTickUs: 27,2 → 25,0 ms`), menekan `bad` `-21%` vs `OFF` (`43 → 34`), serta memangkas `cbMse` `-43%` dibanding `LIVEBR09` (`0,02334 → 0,01323`). Trade-off jujur: `walls` naik (`38` → `75` pada seed 2000-tick ini) saat eksplorasi lebih agresif.
  - **6 Celah `R25–R27` yang Ditutup di `LIVEBR10`**:
    1. **Recursive depth-permuted FHRR bind/unbind (`+d_shift` / `-d_shift`)** aktif penuh di `comprehend_and_prime()::flush_clause()` + `GammaSlot::depth_shift` + endpoint uji `fhrr_test`.
    2. **3-timescale `e-prop`** (`0,50·elig + 0,35·elig_m + 0,15·elig_s`) aktif pada feedback `interact` (`W_val` & `W_pol`), bukan hanya di `step_tick`.
    3. **Full `Beam-20` rollout pada ply `4..9`** memakai model kinematik + peta kognitif (`place_val`/`place_visits`) + `W_q` untuk seluruh kandidat beam tanpa meruntuhkannya ke `neural_cap=1` — bahkan lebih cepat (`26,62 → 25,00 ms/tick`).
    4. **Portabilitas Mobile/WASM**: `engine/CMakeLists.txt` & `engine/build_mobile.sh` (`scalar`, `android arm64-v8a NEON`, `wasm`), deteksi otomatis `AVX2/FMA` di `server.ts` (tidak lagi hardcode `-mavx2 -mfma`), dan lolos kompilasi `-mavx2 -mfma` maupun `-mno-avx2` (`441 KB`).
    5. **`Amygdala` NE-gated (`amygdala_mode = 1`)** sebagai default berdasarkan hasil ablasi 3-mode di atas.
    6. **`SelectiveSSM` (`O(1)`, `8.704 B` state / `12,5 KB` total struktur) + `Int4KnowledgeBank` (`65.536` neuron, `8,45M` sinaps, `4,35 MB`)** dengan ingest & query konsep offline (`char n-gram + token bag`, cosine terkuantisasi asli + exact scan saat `count <= 256`, persistensi di `living_brain.bin`).
  - **Hasil Terukur `LIVEBR10` (Live HTTP + Persistensi)**:
    - Total **265.126 neuron nyata** (`2.982` inti + `65.536` INT8 + `131.072` Ternary + `65.536` INT4) & **38.919.232 sinaps nyata** (`+32,8%` neuron dari `LIVEBR09`), binary **`445 KB`**, RAM aktif **`41,38 MB`**, `living_brain.bin` **`42,37 MB`** (magic **`LIVEBR10`**, **47,1%** dari batas `90 MB`).
    - Closed-loop live (`ticks=145`): `mcQ=144, tcQ=144, sdmQ=144, ssmSteps=145`, persistensi lintas restart terverifikasi (`ticksLived=1066, int4Concepts=1`).
    - Live `ssm_test (delay=512)`: **`100,00%` akurasi, `2,66 µs/tok`, `8.704 B` state**.
    - Live `fhrr_test (depth=6, D=512)`: **`6/6 (100,0%)`, `minSim=0,923`**.
    - Live `int4_test (10.000 pola)`: **`Clean@1=100,00%, Noisy@1=84,20%, 9,47 µs/write, 21,42 µs/query`** dalam **`4,35 MB`**.
    - Live `ingest_knowledge` + parafrase `knowledge_query` (`"fotosintesis"` ← `"tumbuhan cahaya matahari glukosa"`): **`found=true, key="fotosintesis", sim=0,680`**.
    - Catatan jujur: cross-toolchain `aarch64-linux-gnu-g++`, `em++`, dan `emcc` **belum terpasang** di container ini, sehingga file CMake/script siap pakai sudah dibuat tetapi binary ARM/WASM belum dikompilasi di sini. Secara skala pengetahuan umum dan kefasihan bahasa alami bebas, sistem lokal `42 MB` ini tetap jauh di bawah otak manusia (`86 miliar` neuron) maupun LLM frontier.
- **[2026-12-20] Catatan Riset & Arah Arsitektur (Diskusi — Belum Diimplementasikan)**:
  - **Target kognitif**: membangun jembatan antara **ruang abstrak internal (berpikir/membayangkan)** dan **produksi kalimat kata-demi-kata secara inkremental**, mengikuti prinsip biologis (bukan sekadar pencocokan token kosinus atau Transformer raksasa).
  - **Referensi mekanisme manusia yang dicatat**:
    1. *Ruang abstrak / imajinasi* (*predictive processing*, *mental simulation* di prefrontal + hipokampus + DMN + korteks asosiasi multimodal): manusia berpikir dalam representasi non-verbal dulu (niat, relasi sebab-akibat, bayangan visual/spasial, nilai emosional) sebelum kata muncul.
    2. *Cara belajar*: koreksi kesalahan prediksi sensorik-sosial terus-menerus + neuromodulator (`DA/NE/ACh`) + plastisitas lokal (`STDP/e-prop`) + konsolidasi tidur (`SWR`) + *grounding* fisik/sosial bertahun-tahun.
    3. *Menyusun kalimat kata per kata* (model psikolinguistik *Levelt*, bersifat inkremental): **Conceptualizer** (menyusun pesan pra-verbal dari ruang abstrak) → **Formulator** (memilih *lemma*/konsep kata, peran sintaksis, dan urutan tata bahasa di sekitar area Broca / jaringan *left inferior frontal–posterior temporal*) → **Artikulator + self-monitoring** (mengubah ke bunyi/tulisan sambil terus memantau apakah kata yang keluar cocok dengan maksud awal).
  - **Celah utama `LIVEBR10` saat ini**: analog miniatur *Conceptualizer* (`Z1/Z2`, `PBWM`, `FHRR`, `imaginedPath`, `DeliberativeReasoner`, `INT4/SDM`) sudah ada, tetapi **jembatan Formulator/Broca inkremental** (menerjemahkan vektor pikiran abstrak → rangkaian kata sesuai sintaks + *self-monitoring*) dan **pengalaman korpus dialog nyata** belum ada.
- **[2026-12-20] Riset `R30A–R30D` & Integrasi `LIVEBR11` (`BrocaWernickeCore` + `ResidualSelectiveLM`, 266.278 Neuron, 39,04M Sinaps, `52,71 MB` RAM / `53,67 MB` Disk)**:
  - **Eksperimen Lab `R30A` (kegagalan awal → diagnosis → terobosan `R30A-v2`)**:
    - *`R30A` awal (`D=192` superposisi + `W_syn` tanpa memori peran)*: `OpenLoop_ElmanRNN` & `OpenLoop_SelSSM` mencapai `100%` bersih tetapi jatuh ke **`66,00%`** saat `35%` *slip-of-the-tongue*. Sementara `Broca_Wernicke_Loop` awal hanya **`16,00%`** karena crosstalk (`σ=√(6/192)=0,177`) dan `W_syn` tanpa mask `emitted_role` — namun sudah terbukti mampu mendeteksi slip & melakukan self-repair (`"energi koreksi bahaya"`).
    - *`R30A-v2` (terobosan: **Cortical Topographic Subspace Binding + Successive Interference Cancellation (SIC) + `emitted_role` + Wernicke Efference-Copy Self-Monitor**)*:
      | Model | Unseen Combo (`0%` slip) | Unseen Combo (`35%` slip) | **Zero-Shot OOV (`0%` slip)** | **Zero-Shot OOV (`35%` slip)** | Latensi | RAM |
      | --- | ---: | ---: | ---: | ---: | ---: | ---: |
      | `OpenLoop_SelSSM` | `100,00%` | `66,00%` | `0,00%` | `0,00%` | `58,53 µs/tok` | `464,90 KB` |
      | `BW_SIC_Superposed_D512` | `EM=0% / SemOK=86,5%` | `SemOK=86,5%` (`rep=4,39`) | `SemOK=87,25%` | — | `87,42 µs/tok` | `1,02 KB` |
      | `BW_SIC_Subspace_Open` | `100,00%` | `66,00%` | `100,00%` | `66,00%` | `4,59 µs/tok` | `1,02 KB` |
      | **`BW_SIC_Subspace_Closed`** | **`100,00%`** | **`SemOK=100,00%`** (`rep=0,34`) | **`EM=100,00%`** | **`SemOK=100,00%`** | **`4,10 µs/tok` (`14×`↑)** | **`1,02 KB` (`456×`↓)** |
  - **Eksperimen Lab `R30B` & `R30B-v2` (Belajar Bahasa Mentah Tanpa Label Peran)**:
    - *`R30B` (korpus Indonesia tak berlabel, `V=147`)*: `Bigram_Markov` `PPL=2,86 / Top1=66,01%` (`84,41 KB`) vs **`SelSSM_1L_H64`** `PPL=1,44 / Top1=88,11%` (`80,45 KB`, `12,41 µs/tok`) vs **`SelSSM_2L_H64_Res`** `PPL=1,44 / Top1=88,14%` (`129,20 KB`).
    - *`R30B-v2` (ketergantungan jarak jauh `~13` token lintas distraktor)*: `Bigram_Markov` **`51,25%`** | `SelSSM_1L_H64` **`97,25%`** (`49,00 KB`) | **`SelSSM_2L_H64_Res`** **`100,00%`** (`97,75 KB`).
  - **Eksperimen Lab `R30C` → `R30C-v2` (Noise SNR & Honesty Abstention)**:
    - *`R30C` awal*: menangkap noise tak terkalibrasi (`σ=0,08` → L2 norm `0,64`) dan kelemahan trigram murni terhadap typo karakter ganda (`"bahayaa"`).
    - *`R30C-v2` (kalibrasi L2 noise `η` + encoder morfologis **duplicate-collapse + bigram + trigram**)*:
      | Noise `η` | `NoMon` Exact / Halluc | **`Monitor` Exact / Abstain / Halluc** |
      | ---: | ---: | ---: |
      | `0,00` | `100,00%` / `0,00%` | **`100,00%` / `0,00%` / `0,00%`** |
      | `0,35` | `100,00%` / `0,00%` | **`100,00%` / `0,00%` / `0,00%`** |
      | `0,70` | `0,00%` / `100,00%` | **`100,00%` / `0,00%` / `0,00%`** |
      | `1,00` | `0,00%` / `100,00%` | **`91,33%` / `8,67%` / `0,00%`** |
      | `1,40` | `0,00%` / `100,00%` | **`4,33%` / `95,67%` / `0,00%`** |
    - Typo morfologis: `"bahayaa"` → `"bahaya"`, `"makanann"` → `"makanan"`, `"memiliih"` → `"memilih"`, `"amann"` → `"aman"` (`parseConf=1,00`, `minFid=1,00`).
  - **Eksperimen Lab `R30D` (Skala Mobile `< 90 MB`)**:
    - Pada `V=4.096`, `BL=64`, `SelSSM-2L (E=64, H=128, 864.768 param)`: `INT8` total tambahan hanya **`1,09 MB`** (`F32`: `4,30 MB`), dengan kecepatan unbind nyata **`29,94 µs/kata` (`33.402 kata/detik`)**.
  - **Hasil Terukur Integrasi `LIVEBR11` (Live HTTP + Persistensi Backward-Compat `LIVEBR10 → LIVEBR11`)**:
    - Binary `546 KB` (lolos kompilasi `-mavx2 -mfma` **dan** `-mno-avx2` scalar tanpa error/warning).
    - Total **266.278 neuron nyata** & **39.037.235 sinaps nyata**, RAM aktif **`52,71 MB`**, `living_brain.bin` **`53,67 MB`** (magic **`LIVEBR11`**, `59,6%` dari batas `90 MB`; kenaikan dari `42,37 MB` berasal dari buffer `hippo` yang terisi penuh seiring `ticksLived=12.873`, sedangkan `bw_core` sendiri hanya `489.739 B`!).
    - Live `thought_speak_test`: **`zeroShotEmPct=100,00%, slipSemOkPct=100,00%, repairs=67, maxResidual=0,00, 3,51 µs/tok`** (`"aku menganalisis energi koreksi gravitasi orbit karena terbukti"`).
    - Live `broca_monitor_test`: **`η=0,70`: `100,0% Exact / 0,0% Halluc`** | **`η=1,00`: `92,5% Exact / 7,5% Abstain / 0,0% Halluc`** | **`η=1,40`: `3,0% Exact / 97,0% Abstain / 0,0% Halluc`** (vs `NoMon` `100,0%` halusinasi di semua titik!).
    - Perbaikan pasca uji live: ambang `parse_to_thought` dinaikkan `0,48 → 0,62` agar kata asing tak terkait tidak salah cocok. Setelah perbaikan:
      - `"tumbuhan cahaya matahari glukosa"` → **`"pasti aku mengingat fotosintesis karena terbukti"`** (`source=int4_memory, kbSim=0,68, minFid=1,00, residual=0,00`).
      - `"sepertinya aku menghindari bahayaa karena kontradiksi"` → **`"sepertinya aku menghindari bahaya karena kontradiksi"`** (`parseConf=1,00, minFid=1,00, residual=0,00`).
      - `"kwxyz bloop"` → `matchedTokens=0`, jatuh bersih ke kondisi tubuh nyata **`"pasti aku sedang berbelok jalur kanan karena aman"`**.
    - Live `ssm_lm_train` / `ssm_lm_complete`: bertahan lintas restart (`lmVocabSize=31, lmSeqsTrained=3, lexiconSize=79`).
    - **Catatan jujur batas saat ini**: `BrocaWernickeCore` kini sudah benar-benar menjembatani *ruang pikiran abstrak → kalimat kata-demi-kata + self-repair + 0% halusinasi*, tetapi `ResidualSelectiveLM` masih perlu **korpus percakapan Indonesia besar** untuk mengobrol bebas sealami manusia (setelah hanya 3 kalimat latih, ia masih mengulang kata). Tetap bukan pengganti LLM frontier atau `86 miliar` neuron otak manusia.
- **[2026-12-20] Audit Ulang Lab `R31A–R31E`, Pembuangan Seluruh Jalan Pintas Template, & Integrasi `LIVEBR12` (`266.407` Neuron, `39,07M` Sinaps, `53,09 MB` RAM / `53,88 MB` Disk)**:
  - **6 Masalah Nyata `LIVEBR11` yang Ditemukan & Dibuang**:
    1. *Aturan `if/else` langsung di `think_speak`*: sebelumnya `think_speak` membaca `world.energy`/`world.integrity` dengan cabang `if/else`, dan pengetahuan `INT4` memakai template `"mengingat X karena terbukti"` (mengabaikan isi penjelasan!). **Dibuang total.**
    2. *Pemotongan `8×64` band di FHRR*: terlalu kaku memotong `512` dim menjadi 8 subruang terpisah; diganti **Dense Distributed `D=512` FHRR Unitary Phasor Superposition + Distributed SIC** (seluruh 512 dimensi dipakai bersama).
    3. *LM SelSSM-2L tanpa pengkondisian pikiran & jebakan repetisi*: awalan ambigu `"aku harus ..."` kolaps ke 1 pola (`30%`), dan celah *off-by-one* pembaruan refraktori ALIF sempat menyebabkan token kembar (`"glukosa glukosa"`), ditambah *catastrophic forgetting* saat `ingest_knowledge` menimpa memori bahasa.
    4. *Closed-world intent classifier*: input acak seperti `"zxqv blorf 7766"` dipaksa masuk kelas `praise`.
    5. *`interact` vs `think_speak` terpisah*: disatukan ketika bahasa sudah grounded ke `BrocaWernickeCore`, tetap jujur memakai impuls pre-linguistik bila masih tabula rasa awal.
    6. *Bias skala kosinus FHRR pada `K=6..8`*: ambang kosinus tetap (`0,36`) membuat kata pertama ter-superposisi (`1/√8 ≈ 0,354`) salah dianggap rapuh sebelum SIC berjalan; diganti rumus **SNR teoretis informasi step-invariant $\sqrt{S / (S + N_0)}$** (`thr = 0,66`).
  - **Hasil Riset Lab `R31A–R31E` (sebelum/sesudah perbaikan)**:
    - `R31A-v3` (*Dendritic NMDA `tanh(Wd1 z)·σ(Wd2 z)` + Direct Feedback Alignment*, `gamma=3.2/√Z`): `81,46%` MeanFacetAcc (`Z=256 k-WTA=64`, tanpa *weight transport*) vs LVQ Hopfield `68,48%` dan NMDA linear awal `70,58%`.
    - `R31B-v2` (*Thought-Conditioned `SelSSM-2L` + ALIF Lexical Refractory*): `AmbigSteerExact` naik `30,00% → 100,00%`, `AdjRepeat = 0,00%`.
    - `R31C-v2` (*Dense Distributed `D=512` FHRR + SIC*, `K=8..12`, `η=0,75`): `K=8` **`100,00% Exact`**, `K=12` **`99,00%` (SIC)**.
    - `R31D-v2` (*Open-World Intent Net + familiarity/confidence gate*): `100,00%` (`10/10`) termasuk penolakan jujur pada input acak.
  - **Hasil Terukur `LIVEBR12` (Live HTTP + `--lab` 3-Mode + Persistensi Lintas Restart)**:
    - Kompilasi `-mavx2 -mfma` (`640 KB`) dan `-mno-avx2` scalar lolos tanpa error/warning.
    - `--lab` (2000 ticks, `amygMode=1` default): `avgTickUs = 24.270 µs` (`24,3 ms/tick` vs batas `40 ms`), `predMse = 0,00182`, `cbMse = 0,01323`; ablasi `amygMode=0` `bad=43` vs `amygMode=1` `bad=34`.
    - Total **`266.407` neuron nyata** & **`39.067.860` sinaps nyata**, RAM aktif **`53,09 MB`**, file `living_brain.bin` **`53,88 MB`** (magic **`LIVEBR12`**, backward-compat dari `LIVEBR10`/`LIVEBR11`).
    - `NeuralConceptualizer` live: `conceptualizerUpdates = 9.732`, **`conceptualizerAccEma = 96,78%`** (hanya membaca `[Z1, Z2, neuromodulator]`, nol akses ke `world.*`!); benchmark inisialisasi acak `neural_concept_test`: `37,94% → 82,44%` (`118 KB`).
    - `lm_coherence_test` + *Hippocampal Interleaved Replay* + *PFC Working-Memory Closure*: **`AmbigSteerExact = 100,00%`**, **`AdjRepeat = 0,00%`**.
    - `thought_speak_test` (Dense `D=512` FHRR tanpa band slicing): **`ZeroShotEM = 98,33%`, `SlipSemOK = 90,00%` (`repairs = 30`)**.
    - `broca_monitor_test` (`SNR S/(S+N0)`, `thr=0,66`): `η=0,70`: `Exact=99,17%, Halluc=0,83%` | `η=1,00`: `Exact=69,17%, Abstain=30,83%, Halluc=0,00%` (vs `NoMon 14,17%`) | `η=1,20`: `Exact=15,83%, Abstain=84,17%, Halluc=0,00%` (vs `NoMon 35,83%`) | `η=1,60`: `Abstain=100,00%, Halluc=0,00%` (vs `NoMon 90,83%`).
    - Dialog live lintas restart terverifikasi:
      - `"jelaskan apa itu fotosintesis"` → `"fotosintesis adalah tumbuhan hijau mengubah cahaya matahari menjadi glukosa"` (`int4_memory`).
      - `"kenapa hujan menyebabkan bahaya"` → `"hujan menyebabkan jalan licin bahaya"` (`deliberative_proof`).
      - `""` (pikiran tubuh murni) → `"sepertinya aku harus berbelok jalur kanan karena kritis"` (`neural_conceptualizer, minFid=0,999`).
      - `"zxqv blorf 7766"` → `"aku belum pasti memahami maksud itu jelaskan lagi"` (`epistemic_abstain, abstained=true`).
  - **Batas Jujur yang Masih Tersisa**:
    1. Leksikon & kosakata LM aktif baru ~`102–127` kata dan `int4Concepts=3` (karena belum diberi korpus percakapan/pengetahuan offline ratusan ribu entri), sehingga kalimat terbuka di luar materi yang pernah diajarkan masih pendek/terbatas.
    2. Pemahaman konteks wacana multi-kalimat panjang & tata bahasa Indonesia yang kaya variasi gaya bicara belum setara manusia dewasa atau LLM frontier (`86 miliar` neuron biologis vs `266 ribu` neuron lokal saat ini).
- **[2026-12-20] Riset Lintas Ilmu `R32A–R32D` & Integrasi Penuh `LIVEBR13` (`266.439` Neuron, `39,07M` Sinaps, `53,22 MB` RAM / `54,26 MB` Disk)**:
  - **4 Terobosan Riset & Lab yang Diterobos & Diintegrasikan**:
    1. **Konteks Percakapan Panjang Bernuansa (`R32A` — `TitansDiscourseWorkspace`)**: memori *fast-weight* $O(1)$ berbasis *surprise-gated momentum + delta rule* (`M`, `S` $32\times 32$) + 8 slot *Global Neuronal Workspace* (GNW) pelacak status entitas dan nuansa wacana (`factual`, `negated`, `hypothetical`, `uncertain`) serta koreksi mendadak tengah dialog (`"ternyata ..."`, *"seandainya ..."*).
       - Hasil terukur (`titans_test`, 64+ turn ber-distraktor): **`Recall = 87,50%`, `Correction Overwrite = 100,00%`, `Nuance Accuracy = 87,50%`, `4,87 µs/turn`, `10,26 KB`**.
       - Uji live `think_speak` lintas 15 distraktor: `"seandainya gerbang terbuka"` diingat sebagai `NUANCE=hypothetical` (`"gerbang dalam skenario seandainya terbuka"`), sementara `"kapsul adalah stabil"` → `"ternyata kapsul adalah kritis"` tertimpa bersih ke `kritis`.
    2. **Berpikir Kreatif & Analogi Lintas Domain (`R32B` — `DMNCreativeAnalogizer`)**: pemetaan relasi struktural *Unitary Complex FHRR* ($T = B \odot A^*,\; Q = T \odot C$, `HD=256`) + alur **DMN Divergent → Salience Filter → ECN Causal + Analogical Coherence** untuk sintesis konsep baru.
       - Hasil terukur (`analogy_test`, 30 pasang lintas domain): **`Analogy = 100,00%`, `Novel Blend = 100,00%`, `Coherent Blend = 100,00%`, `395,67 µs`**.
       - Uji live: `analogy_solve("jantung", "darah", "baterai")` → **`"arus"`** (`skor=1,000, runnerUp=0,104`); `creative_blend("jantung", "arus")` → **`"jantung + arus -> darah"`** (`novelty=0,96, coherence=0,425`).
    3. **Membangun Teori Kausal & Falsifikasi Popperian (`R32C` — `AbductiveTheoryEngine`)**: penemuan DAG kausal episodik (`MAX_P=48`, `MAX_EP=256`) dengan reduksi transitif *D-separation*, abduksi 2-hop antar-studi terputus (*disjoint abduction*), dan pembelahan variabel pengganggu (*Popperian confounder splitting* saat $A \land \neg C \to B$ bertolak belakang dengan $A \land C \to \neg B$).
       - Hasil terukur (`theory_test`): **`Causal DAG F1 = 85,71%`, `Disjoint Abduction = 100,00%`, `Popper Revision = 100,00%`, `splits=2`, `0,04 ms`**.
       - Uji live `abduce_observe`: mengamati episode `infeksi+demam (¬antipiretik)` dan `infeksi+antipiretik (¬demam)` memicu split oleh `antipiretik` (`+0,20` vs `¬0,833`) dan mengabduksi akar `infeksi → demam` (`skor=0,733`).
    4. **Morfologi Terbuka Bahasa Indonesia & Voting 3-Kolom Thousand-Brains (`R32D`)**: dekomposisi afiks + restorasi asimilasi nasal KTSP (`meN-/di-/ber-/ter-/peN-/-kan/-an`, `morph_embed`) + voting konsensus softmax-margin lintas 3 kolom korteks (`Vision`, `Olfaction`, `Acoustic` → `tbAgreement`, `tbConsensusConf`) di `step_tick`.
       - Hasil terukur (`morpheme_test`): **`OOV Stem = 100,00%`, `OOV Role = 100,00%`, `3-Column Consensus = 100,00%`** (vs `80,33%` kolom tunggal saat oklusi berat), `0,63 µs/sampel`.
       - Uji live: `ingest_knowledge("ajar", ...)` lalu `knowledge_query("pengajaran")` → **`found=true, key="ajar", morphedStem="ajar"`**; input acak `"zqwxv plmkj"` ditolak jujur (`abstained=true, source="epistemic_abstain"`).
  - **Verifikasi Build, Performa, & Persistensi**:
    - Kompilasi `-mavx2 -mfma` dan `-mno-avx2` scalar lolos `exit 0`; `--lab 1` (`2000` ticks): **`25,16 ms/tick`** (`< 40 ms` batas 25 Hz), `predMse = 0,00182`, `cbMse = 0,01323`.
    - `living_brain.bin`: header `LIVEBR13` (**backward-compatible** upgrade otomatis dari `LIVEBR10/11/12`), ukuran **`54,26 MB`** (`60,3%` dari batas `90 MB`).
    - **Evaluasi Jujur Batas yang Masih Tersisa**: tanpa miliaran neuron/sinaps dan tanpa pralatih korpus miliaran kata seperti otak manusia dewasa (`86 miliar` neuron, `~100 triliun` sinaps) atau LLM raksasa, kedalaman pengetahuan dunia terbuka, kelancaran esai bebas multi-halaman, dan kekayaan nuansa sosial/metafora sehari-hari tetap dibatasi oleh ukuran kosakata & jumlah konsep yang sudah diajarkan ke bank memori lokal (`< 90 MB`).
- **[2026-12-21] Ekspansi Anggaran `250 MB` & Terobosan Lintas Ilmu `R33A–R33E` → `LIVEBR14` (`1.057.943` Neuron, `146,10M` Sinaps, `151,12 MB` RAM / `141,17 MB` Disk)**:
  - **5 Terobosan Riset & Lab yang Diterobos & Diintegrasikan (A–Z)**:
    1. **Korteks Prefrontal 3-Tingkat + Sinkronisasi Fase Kuramoto + Glia Astrosit (`R33A` — `hierpc_kuramoto_test`)**: ekspansi Predictive Coding hierarkis menjadi **`Z1=640 (k-WTA 48)` → `Z2=160` → `Z3=96`** dengan kopling *top-down* tiga lapis (`pred_mse: 0 -> 0`, **`Retention = 100%`**), osilator fase Kuramoto (`kuramotoR = 0,8473` live; uji **`Coherent R = 0,9971`** vs **`Chimeric R = 0,0345`**), serta **Astrocyte Metabolic Glial Plasticity** (`astroMean = 0,1218`) yang menstabilkan eksitabilitas jangka panjang tanpa lonjakan energi.
    2. **Peta Kognitif 20×20 Continuous Attractor Network + Basal Ganglia D1/D2 Go/NoGo + Horizon Serotonin 5-HT (`R33B` — `bg_can_test`)**: navigasi kognitif ditingkatkan dari `8×8/16×16` menjadi **`20×20 = 400` sel** dengan dinamika CAN berlanjut (`canMeanError = 0,0082`, live `canError = 0,0019`), pemetaan keputusan **Basal Ganglia Direct/Indirect D1/D2** (`bgGo = 0,0892, bgNoGo = 0,4209`), dan modulasi kesabaran temporal **5-HT** (`fiveHtHorizon = 0,9024`, live `0,9554`).
    3. **Skala Memori 1 Juta+ Neuron Terkuantisasi + SDM Rank-65536 (`R33C`)**:
       - `SparseDeltaMemory`: **`2.048` slot × `D=64`** (`33,55 MB`) → **`Recall@1 = 100,00%`, `Overwrite = 100,00%`, `7,01 µs/write`**.
       - `Int8MicroCortex`: **`262.144` neuron (`33,69M` sinaps, `35,26 MB`)**, uji `25.000` pola (`probe=24`) → **`Clean@1 = 100,00%, Noisy@1 = 100,00%, 33,53 µs/query`**.
       - `TernaryCortexBank`: **`524.288` neuron 2-bit (`67,24M` sinaps, `17,86 MB`)**, uji `50.000` pola (`probe=48`, AVX2 POPCOUNT) → **`Clean@1 = 100,00%, Noisy@1 = 100,00%, 65,39 µs/query`**.
       - `Int4KnowledgeBank`: **`262.144` neuron INT4 (`33,69M` sinaps, `19,21 MB`)**, uji `25.000` pola → **`Clean@1 = 100,00%, Noisy@1 = 95,30%, 73,59 µs/query`**.
    4. **Wacana Panjang `128-Turn` & Bahasa `SelSSM-3L` + `NeuralConceptualizer` 160-D (`R33D` — `titans128_test`, `selssm3_test`)**:
       - `TitansDiscourseWorkspace` (`MD=64, MAX_SLOTS=24, 40,5 KB`): pada **`128` turn & `16` entitas ber-distraktor** → **`Recall@128T = 100,00%, Correction Overwrite = 100,00%, Nuance Accuracy = 100,00%, 13,82 µs/turn`**.
       - `ResidualSelectiveLM` **`3-Layer` (`E=64, H=192, TD=48, LM_MAX_V=2048, 16,54 MB`)** + ALIF *2-gram refractory anti-loop* → **`SteerExact = 100,00%, AdjRepeat = 0,00%`**; `SelectiveSSM` dunia ditingkatkan ke **`H=128, IN=32`**.
       - `NeuralConceptualizer` membaca `[Z1(640), Z2(160), Z3(96), neuromodulator]` (`HD=160`) tanpa akses `world.*` → uji acak `37,94% -> 83,11%` (`365,6 KB`).
    5. **Mesin Kausal Intervensi Pearl `do(X)` + Kontrafaktual 3-Langkah (`R33E` — `do_calculus_test`)**:
       - `AbductiveTheoryEngine` (`MAX_P=128, MAX_EP=1024, Bit128`) mendukung penyesuaian *backdoor* Pearl $P(Y \mid \text{do}(X))$ serta abduksi–intervensi–prediksi kontrafaktual 3-langkah dan deteksi pembalikan *Simpson's Paradox*: **`P_obs(Y|X=1)=0,4355 < P_obs(Y|X=0)=0,5645`** terbalik oleh **`P(Y|do(X=1))=0,5497 > P(Y|do(X=0))=0,4503`** (**`simpsonReversed = true`, `ACE = +0,0993`, `detectedConfounder = "kritis"`**, `cfDelta = +0,1003`, `0,063 ms`), lengkap dengan antarmuka interaktif **`do_query`**, **`counterfactual_query`**, dan prompt alami **`do(terapi) -> sembuh`** di `think_speak`.
  - **Verifikasi Build, `--lab` 3-Mode, & Persistensi (`LIVEBR14`)**:
    - Kompilasi `-mavx2 -mfma -fopenmp` (`859 KB`) maupun `-mno-avx2` scalar lolos bersih (`exit 0`); `--lab` 2000 ticks tanpa NaN (`amygMode=0`: `37,44 ms/tick, good=39, bad=42, walls=57`; `amygMode=1`: `39,37 ms/tick, good=19, bad=35, walls=49`; `amygMode=2`: `40,41 ms/tick, good=23, bad=24, walls=67`).
    - Total aktif: **`1.057.943` neuron nyata** & **`146.098.900` sinaps nyata**, RAM state **`158.459.975 B` (`151,12 MB`)** dan disk `living_brain.bin` **`148.028.109 B` (`141,17 MB`, header `LIVEBR14`, migrasi otomatis dari `LIVEBR13`)** — berada di **`60,4%` / `56,5%`** dari batas **`250 MB` (`262.144.000 B`)**.
    - **Evaluasi Jujur Batas yang Masih Tersisa**: meski skala memori terkuantisasi telah menembus `1,058 juta` neuron dan `146 juta` sinaps secara lokal tanpa Transformer/template, ia tetap **belum setara** otak manusia biologis (`~86 miliar` neuron, `~100 triliun` sinaps) maupun LLM bermiliar-miliar parameter dalam kelancaran prosa terbuka di luar kosakata/konsep yang pernah diajarkan (`epistemic_abstain` pun masih dapat berulang pada frasa yang baru bermigrasi sebelum dilatih beberapa *epoch* tambahan), serta tetap bergantung pada pengalaman/pengajaran korpus lokal agar pengetahuannya kaya.
- **[2026-12-21] Reformasi Arsitektur Total `R34A–R34E` → `LIVEBR15` (0 Neuron Bank Pasif, `797.223` Neuron 100% Aktif, `CTGW` Terpadu)**:
  - **Masalah `LIVEBR14` yang Dibongkar Total**: pada `LIVEBR14`, `~99,1%` dari `1,058` juta neuron (`Int8MicroCortex`, `TernaryCortexBank`, `Int4KnowledgeBank`, `SparseDeltaMemory`) hanyalah bank pencarian statis pasif, sementara alur `run_think_speak_locked()` masih bekerja sebagai *switchboard router* berantai (`if / else if`).
  - **2 Pilar Arsitektur Baru `LIVEBR15` ("Satu Otak", bukan rak modul)**:
    1. **`ActivePredictiveCortex` Dual-CLS (`0` Bank Pasif, `786.432` Neuron Komputasi Aktif)**: menghapus total keempat bank statis (`0` sisa kode/simbol `Int8MicroCortex`, `TernaryCortexBank`, `Int4KnowledgeBank`, `SparseDeltaMemory`) dan menggantinya dengan dua lembar korteks prediktif aktif berbasis energi Krotov–Hopfield (`D=128, beta=34, AVX2/Scalar`): **`neocortex` (4 patch = `524.288` neuron aktif)** dan **`hippocampus_sheet` (2 patch = `262.144` neuron aktif)**. Setiap penulisan & pemanggilan menjalankan *iterative attractor settling* dengan inhibisi lateral top-K, residu error prediktif (`neocortexResidual`), serta konsolidasi *Sharp-Wave Ripple* (`consolidate_to`) yang memprioritaskan konsep semantik (`ktype != 0`) lebih dulu.
       - Hasil uji live (`active_cortex_test`, `8.000` item + `64` konsep): **`786.432` neuron aktif (`passiveNeurons = 0`), `100.761.600` sinaps, `Clean@1 = 100,00%`, `Noisy@1 = 84,00%`, `SWR Consolidated = 512`, `SWR Lossless = 100,00%`, `2,55 µs/write`, `34,08 µs/settle`, `107,35 MB`**.
    2. **Cortico-Thalamic Global Workspace (`CTGW`) + Ekspansi Inti Kortikal (`Z1=1024, Z2=384, Z3=192`, `CAN 24×24`, `SelSSM-3L 256h/64t`)**: membuang perutean *switchboard* `if/else` di `run_think_speak_locked()` dan menyatukan 6 aliran kognitif serentak (`Body/HierPC`, `Neocortex-524K`, `Hippocampus-262K`, `Titans-WM`, `Causal/FHRR`, `Abstain-Gate`) ke kompetisi non-linear *Global Neuronal Workspace* + sinkronisasi fase Kuramoto (`CTGW_DIM = 192`, 5 *sweep*).
       - Hasil uji live (`ctgw_unified_test`): **`6/6` kasus (`100,00%`), `Kuramoto Body R = 0,987`, `Kuramoto Abstain R = 0,600`, `0,168 ms`**.
       - Hasil uji lab lintas-komponen (`LIVEBR15` live HTTP): `hierpc_kuramoto_test` (**`Retention = 100,00%, R_coh = 0,9942`**), `bg_can_test` (`24×24`, **`canMeanError = 0,0068`**), `do_calculus_test` (**`simpsonReversed = true, ACE = 0,0993, confounder = "kritis"`**), `titans128_test` (**`128` turn = `100,00%`, koreksi = `100,00%`, nuansa = `100,00%`**), `selssm3_test` (`256h/64t`, **`SteerExact = 100,00%, AdjRepeat = 0,00%`**), `think_speak` (`"apa fungsi fotosintesis"` → `ctgw_hippocampus_active`, `"zqwxv plmkj"` → `ctgw_epistemic_abstain`).
  - **Verifikasi Build, `--lab` 3-Mode, & Persistensi (`LIVEBR15`)**:
    - `--lab` 2000 ticks (AVX2 `-march=native`): mode `0` `26,59 ms/tick` (`predMse=0,00233`), mode `1` `26,05 ms/tick` (`predMse=0,00193`), mode `2` `26,84 ms/tick` (`predMse=0,00378`); scalar `-std=c++17` mode `1`: `28,82 ms/tick`.
    - Total aktif: **`797.223` neuron (`100%` aktif, `passiveBankNeurons = 0`)** & **`105.847.380` sinaps**, RAM state **`187.229.377 B` (`178,56 MB`)** dan `living_brain.bin` **`173.188.526 B` (`165,17 MB`, header `LIVEBR15`, `ticksLived = 36.064`)** — nyaman di bawah batas **`250 MB` (`262.144.000 B`)**.
    - **Evaluasi Jujur Celah yang Masih Ada**: `797.223` neuron tetap terlampau jauh dari skala otak manusia (`~86 miliar` neuron); pembentukan representasi bahasa masih bertumpu pada proyeksi leksikal/morfemik berbasis hash (`NeuralHash`) sehingga generalisasi semantik terbuka & refleksi diri otonom manusiawi belum tercapai sepenuhnya.
