ZPG - souhrn projektu (Tomas Vyletal, vyl0034)
Pozn.: casti kodu byly vytvoreny nebo upraveny s pomoci AI (Claude, Anthropic) - oznaceno v hlavicce kazdeho souboru.
3D model loginu (models/vyl0034_logo.h) byl vygenerovan s pomoci AI a exportovan skriptem z Blenderu.

SCENY A OVLADANI
  1 Trojuhelnik + ctverec (4. vrchol zluty) + kulicka jinym shader programem    SPACE = prohozeni poradi transformaci
  2 Kulicka          3 Les (teren, 80 stromu, 40 keru, slunce, 3x hodiny)      4 Vlastni login
  5 Slunecni soustava   6 Ctyri koule (konstantni / Lambert / Phong / Blinn)   7 Hodiny
  8 Normaly (vlevo chybne, vpravo spravne)   9 Odvracena strana (presvit / orezano)   0 Nocni les se svetluskou
  T Textury + skybox   U Ucebna EB408   G Nocni les - hra s vice svetly   K Bezier - vlak + instancovany les
  W/S/A/D pohyb, Q/E nahoru/dolu, prave tlacitko mysi = rozhlizeni (kurzor se nezamyka; jen ve hre G je
  zamerovac uprostred, TAB prepne na viditelny kurzor). R = spravna / chybna reakce na zmenu velikosti okna.
  I/V/M = identifikace / vkladani / pohyblivy model, N = dalsi model, X = smazat vybrany, C = zrusit bod A.
  F baterka, L mesic, B okraj kuzele reflektoru. Chyba v shaderu: spustit s parametrem --broken.

CV2  VBO+VAO, vertex + fragment shader (GLAD). Chybny shader (broken.frag) -> vypise chybu a aplikace skonci.
     Ctverec ze dvou trojuhelniku, 4. vrchol zluty. Vice modelu s ruznymi shader programy najednou. Relativni cesty.
CV3  ShaderProgram::setUniform - pretizene metody, kontrola existence promenne (location == -1).
     Trida Scene, prepinani scen klavesami, les > 10 stromu a keru + slunce, login jako podpis ve scenach.
     Tridni diagram: class_diagram.png (zdroj class_diagram.dot).
CV4  Modelova matice v shaderu, transformace pres navrhovy vzor Kompozit (Transform, TransformComposite,
     Translate/Rotate/Scale + dynamicke varianty zavisle na case).
     Test poradi (scena 1, SPACE):
       T*R (nejdriv posun, pak rotace v zapisu) -> vrchol se nejdriv otoci kolem sveho stredu a pak posune:
                trojuhelnik se toci na miste.
       R*T -> vrchol se nejdriv posune a pak otoci kolem pocatku: trojuhelnik obiha po kruznici kolem [0,0].
       Duvod: nasobeni matic neni komutativni a na vrchol se aplikuje matice nejblize vektoru jako prvni (M * v).
     Les: stromy a kere maji nahodnou pozici, rotaci a meritko (slozena transformace).
     Slunecni soustava: Zeme = Rotace(t) * Posun(r) -> obeh kolem Slunce. Mesic pouziva STEJNOU slozenou
     transformaci obehu Zeme a k ni pridava svou Rotace(t) * Posun(r2) -> obiha Zemi a s ni i Slunce.
     Meritko je az na konci, aby nemenilo polomery obehu.
CV5  Camera (view + projection), Observer: kamera pri zmene upozorni ShaderProgramy (viewMatrix, projectionMatrix).
     Hodiny jednim draw callem, rucicky rozliseny barvou vrcholu ve vertex shaderu (clock.vert), v lese bez deformace.
CV6  Ctyri osvetlovaci modely (constant, lambert, phong, blinn). Slunce konstantni, planety Phong/Blinn, rakety.
     Scena se 4 koulemi a bodovym svetlem uprostred; pri uzkem vysokem okne zustavaji koule kulate.
CV7  Normalova matice transpose(inverse(mat3(M))) vs. chybne mat3(M) (scena 8). Presvit zrcadlove slozky na odvracene
     strane pri exponentu 1 a jeho orezani (scena 9). R = chybna / spravna aktualizace viewportu a perspektivy.
     Nocni les s jednou svetluskou a utlumem 1/(kc + kl*d + kq*d^2) (scena 0).
CV8  stb_image, vice modelu s ruznymi texturami (Shrek, Fiona, kadibudka), skybox (cubemap).
     Ucebna EB408 s dvermi, tabuli (tema ZPG - Phonguv model), lavicemi a zidlemi + dalsi modely.
CV9  Picking pres stencil buffer (unikatni ID 1..255), glm::unProject -> vlozeni modelu do bodu kliknuti,
     pohyb modelu mezi body A a B: X(t) = A + t(B - A), t v <0,1>; klik na pohybujici se model ho smaze.
     Rezimy I/V/M, vkladani v lese, ucebne, texturach a ve hre.
CV10 Vice svetel najednou (pole uniform struktur): bodove, smerove (mesic) a reflektor (lampa, baterka).
     Baterka je spojena s kamerou; B prepina 4 varianty okraje kuzelu (ostry, linearni, smoothstep, cos^n).
     Hra "Chyt svetlusky": 8 svetlusek s nahodnym pohybem, kazda je bodove svetlo; po chyceni zhasne.
CV11 Bezierovy krivky a instancing (scena K):
     1a) BezierMotion = dynamicka transformace, dostane ridici body (BezierSpline) a pocita pohyb po krivce
         B(t) = (1-t)^3 P0 + 3(1-t)^2 t P1 + 3(1-t) t^2 P2 + t^3 P3. Kubika se 4 body je ve vzduchu (oranzove tecky),
         mala lokomotiva po ni jezdi tam a zpet.
     1b) Ridici body jsou kulicky (zlute = body na krivce, modre = "ucha"). Klik (rezim I) bod vybere,
         sipky ho posouvaji v X/Z, PgUp/PgDn v Y. Krivka, koleje i pohyb se hned prepocitaji.
     2)  BezierSpline = navazujici kubicke segmenty, body 3k lezi na krivce, segment k = body 3k..3k+3.
         Koleje jsou uzavrena spline ze 4 segmentu (12 ridicich bodu).
     3)  Derivace B'(t) = 3[(1-t)^2 (P1-P0) + 2(1-t)t (P2-P1) + t^2 (P3-P2)] = tecny vektor.
         Vlak, prazce i kolejnice se natoci podle nej (frameMatrix: forward = tecna, right = up x forward).
         Spojitost (klavesa O):
           C0 - segmenty se jen dotykaji, v uzlu muze vzniknout ostry roh -> vlak se skokove otoci.
           G1 - ucha lezi na jedne primce, smer tecny je spojity (zadny roh), ale delka B'(t) skace.
           C1 - ucha jsou zrcadlova, tecny vektor je spojity i co do velikosti.
         Rozdil G1 / C1 je videt s klavesou P (pohyb podle parametru t): rychlost je umerna |B'(t)|,
         takze pri G1 vlak v uzlu skokove zrychli / zpomali, pri C1 ne. Pri pohybu podle delky oblouku
         (vychozi) jede vlak stale stejnou rychlosti.
     4)  Instancing: InstancedObject ulozi modelove matice vsech instanci do jednoho VBO (atributy 4-7,
         glVertexAttribDivisor = 1) a kresli je jednim glDrawArraysInstanced. 10 000 stromu (4 modely po 2 500)
         + 40 000 trsu travy = 5 draw callu; instancovane jsou i prazce, kolejnice a cary k uchum.
