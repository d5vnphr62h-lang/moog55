# 902 — Voltage Controlled Amplifier (Wiskundig Contract Draft)

> **Status:** Conceptcontract (`draft`). Dit document definieert het referentiemodel voor de 902 VCA naast de bestaande C-engine.

## 1. Kernrelatie (differentiële in- en uitgang)

De 902 versterkt het verschilsignaal $x = x_1 - x_2$ met een gain $G(V_c)$ die afhangt van de effectieve stuurspanning $V_c = \mathrm{clamp}(V_{\mathrm{cv}} + V_{\mathrm{offset}}, 0, V_{\max})$:

$$y_1 = G(V_c) \cdot (x_1 - x_2)$$
$$y_2 = -y_1$$

Waarbij in het genormaliseerde referentiemodel geldt: $V_{\max} = 1.0$.

## 2. Gain-modi

* **Lineaire modus (`linear`):**
  $$G_{\mathrm{lin}}(V_c) = \frac{V_c}{V_{\max}}$$
* **Exponentiële modus (`exponential`):**
  $$G_{\mathrm{exp}}(V_c) = \begin{cases} 0 & \text{als } V_c \le 0 \\ 10^{\frac{D_{\mathrm{dB}}}{20} \cdot \left(\frac{V_c}{V_{\max}} - 1\right)} & \text{als } V_c > 0 \end{cases}$$
  Met een standaard dynamisch bereik $D_{\mathrm{dB}} = 80\text{ dB}$ als softwaretestreferentie (geen historische fabriekskalibratie).

## 3. Domein- en foutcontract

| Situatie | Verwacht gedrag |
| :--- | :--- |
| $x_1, x_2, V_{\mathrm{cv}}$ is `NaN` of $\pm\infty$ | Afwijzen (`invalid_input`) |
| `mode` niet in `{"linear", "exponential"}` | Afwijzen (`invalid_mode`) |
| $V_{\max} \le 0$ of niet-eindig | Afwijzen (`invalid_parameter`) |
| $D_{\mathrm{dB}} \le 0$ of niet-eindig | Afwijzen (`invalid_parameter`) |
| $V_{\mathrm{cv}} + V_{\mathrm{offset}} < 0$ of $> V_{\max}$ | Expliciete begrenzing op $[0, V_{\max}]$ (voorkomt negatieve gain) |
| Berekende $y_1$, $y_2$ of tussenresultaat $(x_1 - x_2)$ is niet-eindig | Afwijzen (`numeric_overflow`) |
