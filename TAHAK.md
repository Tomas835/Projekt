# Tahák k obhajobě ZPG (vyl0034)

## Co dělá který soubor

| Soubor | K čemu je |
|---|---|
| `main.cpp` | Vytvoří `Application` a zavolá `initialization → createShaders → createModels → createScenes → run`. |
| `Application.cpp` | Okno (GLFW), GLAD, callbacky myši a okna, vytvoření shaderů a modelů, klávesy, vykreslovací smyčka. |
| `ApplicationScenes.cpp` | Jedna metoda = jedna scéna (`createForestScene()` …). |
| `ApplicationInteraction.cpp` | Picking přes stencil, unProject, vkládání a pohyb modelů, posílání světel do shaderů. |
| `ShaderProgram` | Načte a zkompiluje vertex + fragment shader, `setUniform` (přetížené), observer kamery. |
| `Camera` | View matice (`lookAt`) a projekční matice (`perspective`), při změně upozorní shadery. |
| `Model` | VBO (data vrcholů na GPU) + VAO (jak data číst), `glDrawArrays`. |
| `ModelFactory` | Funkce, které z polí floatů udělají `Model` (čtverec, hodiny, koule s barvou…). |
| `DrawableObject` | Model + shader + transformace (+ textura, ID pro picking). |
| `Scene` | Seznam objektů a světel jedné scény, start kamery, skybox. |
| `Transform.h` | Kompozit transformací: `Translate`, `Rotate`, `Scale`, dynamické varianty, `TransformComposite`. |
| `Texture`, `CubemapTexture`, `Skybox` | 2D textura přes stb_image, cubemapa a krychle oblohy. |
| `ObjLoader` | Načtení .obj (pozice, normály, uv). |
| `Terrain` | Výška terénu v bodě (x, z), aby stromy stály na zemi. |

## Typické otázky

**VBO vs VAO?** VBO je buffer s daty vrcholů na grafické kartě. VAO si pamatuje, jak data číst: který atribut (location), kolik složek, jaký stride a offset (`glVertexAttribPointer`).

**Proč `glUseProgram(0)`?** Odpojí aktuální shader program, takže se omylem nenastaví uniform nebo nevykreslí něco jiným programem.

**Proč kontrola `glGetUniformLocation == -1`?** Proměnná v shaderu neexistuje (překlep, nebo ji kompilátor vyhodil, protože se nepoužívá). Zápis na -1 se ignoruje, takže bez kontroly chybu nenajdeš.

**Proč `vec4(position, 1.0)` a matice 4×4?** Homogenní souřadnice (projektivní prostor). Díky 4. složce jde posun zapsat jako násobení maticí, takže všechny transformace se dají skládat násobením. Bod má w = 1, vektor (směr) w = 0, a ten se proto neposouvá.

**Záleží na pořadí T·R a R·T?** Ano, násobení matic není komutativní. Na vrchol se jako první aplikuje matice nejblíž vektoru (`M * v`).
- `T·R·v`: nejdřív otočení kolem vlastního středu, pak posun, takže se trojúhelník točí na místě.
- `R·T·v`: nejdřív posun, pak otočení kolem počátku, takže trojúhelník obíhá po kružnici.
- Ukázka je ve scéně 1, přepíná se klávesou SPACE.

**Sluneční soustava?** Země = `Rotate(t) · Translate(r)` (oběh). Měsíc použije stejnou složenou transformaci oběhu Země a přidá svou vlastní `Rotate(t) · Translate(r2)`, takže obíhá Zemi a spolu s ní i Slunce. Měřítko je až na konci, aby neměnilo poloměry oběhů.

**Kompozit?** `Transform` je společné rozhraní s `matrix(time)`. Listy jsou `Translate`/`Rotate`/`Scale`, `TransformComposite` obsahuje děti a jejich matice vynásobí. Kompozit může obsahovat další kompozit (Měsíc obsahuje oběh Země).

**Proč Observer u kamery?** Kamera nemusí vědět, co shadery dělají. Při pohybu jen zavolá `notify()` a každý přihlášený `ShaderProgram` si nastaví `viewMatrix`, `projectionMatrix` a `viewPosition`. Matice se tak posílají jen při změně, ne každý snímek.

**Kamera – úhly?** `target = (sin α · cos φ, cos α, sin α · sin φ)`, myš mění φ (vodorovně) a α (svisle). α je omezené, aby se kamera nepřetočila přes pól. View = `lookAt(eye, eye + target, up)`.

**Projekce a změna okna?** `glViewport(0, 0, w, h)` a znovu `perspective(fov, w/h, 0.1, far)`. Bez nového poměru stran se koule roztáhnou na elipsy (klávesa R ukazuje chybnou variantu). `zNear` nesmí být 0, protože by se rozbil z-buffer.

**Hodiny jedním draw callem?** Celý model je v jednom VBO. Ve vertex shaderu se podle barvy vrcholu pozná ručička (červená = sekundová, zelená = minutová, modrá = hodinová) a otočí se o úhel podle času (`clockSeconds`).

**Osvětlovací modely:**
- Konstantní = jen ambient.
- Lambert = ambient + `max(dot(N, L), 0)`.
- Phong = ambient + diffuse + `pow(max(dot(V, R), 0), h)`, kde `R = reflect(-L, N)`.
- Blinn-Phong = ambient + diffuse + specular přes `H = normalize(L + V)` a `pow(max(dot(N, H), 0), h)`. Potřebuje vyšší exponent pro stejně velký odlesk.

**Normálová matice?** `transpose(inverse(mat3(M)))`. Při nestejnoměrném měřítku by `mat3(M) · n` dala normálu, která už není kolmá k povrchu, a osvětlení je pak špatně (scéna 8).

**Odlesk na odvrácené straně?** Při exponentu 1 vyjde zrcadlová složka kladná i tam, kam světlo nesvítí. Oprava: počítat specular jen když `dot(N, L) > 0` (scéna 9).

**Útlum světla?** `1 / (kc + kl·d + kq·d²)`. Kvadratický člen zajistí, že světluška svítí jen kousek kolem sebe.

**Textury?** stb_image načte obrázek, `glTexImage2D` ho nahraje na GPU, `glGenerateMipmap` a filtrování, model má navíc uv souřadnice (atribut 3). Ve fragment shaderu se barva čte přes `texture(sampler, uv)`. Víc textur = každý objekt si před kreslením nabinduje svou (`texture->bind(0)`).

**Skybox?** Krychle kolem kamery s cubemapou, kreslí se první a bez zápisu do hloubky. Z view matice se bere jen rotace (`mat4(mat3(V))`), takže k obloze nikdy nedojdeš.

**Picking (stencil)?** Každý objekt má ID 1–255 a při kreslení ho zapíše do stencil bufferu (`glStencilFunc(GL_ALWAYS, id, 0xFF)` a `glStencilOp(KEEP, KEEP, REPLACE)`). Po kliknutí se přečte `glReadPixels(..., GL_STENCIL_INDEX, ...)`. Y se otáčí, protože okno má počátek nahoře a OpenGL dole.

**unProject?** Z pozice kurzoru (x, y) a hloubky z depth bufferu spočítá bod ve světě: inverze (P·V) a dělení w. Tam se vloží model (režim V).

**Pohyb mezi body?** `X(t) = A + t·(B − A)`, kde t ∈ ⟨0, 1⟩ roste s časem a pak se vrací. Klik na pohybující se model ho smaže.

**Typy světel (cv10):**
- Bodové = pozice + útlum.
- Směrové = jen směr, paprsky rovnoběžné, bez útlumu (měsíc).
- Reflektor = bodové + kužel; mimo úhel je světlo 0, okraj se zeslabuje (klávesa B: ostrý, lineární, smoothstep, cos^n).
- Baterka je reflektor, který každý snímek dostane pozici a směr kamery.
- Všechna světla se posílají jako pole `lights[i]` a shader je v cyklu sčítá.

## Ovládání
- Scény: `1`–`9`, `0`, `T` (textury), `U` (učebna), `G` (hra).
- Pohyb: `WASD`, `Q`/`E`; pravé tlačítko myši = rozhlížení.
- Interakce: `I`/`V`/`M` režim, `N` další model, `X` smazat, `C` zrušit bod A.
- Světla: `F` baterka, `L` měsíc, `B` okraj kužele.
- Ostatní: `R` správně/chybně změna okna, `SPACE` pořadí transformací. Spuštění s `--broken` ukáže chybu v shaderu.
