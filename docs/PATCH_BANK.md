# M55 Pocket patchbankcontract

## Indeling

- **Factory 01–12:** twaalf vaste fabriekspatches. De webplayer laadt deze rechtstreeks uit de versiebeheerste patchbestanden. De SAVE-knop schrijft nooit naar een fabriekspatch.
- **USER 1–4:** vier afzonderlijke gebruikersslots in browseropslag (`m55.user.slot.1` t/m `m55.user.slot.4`).
- **M55 INIT:** een afzonderlijke werkbuffer, geen factory- of userslot. Deze wordt bij het starten geladen en blijft bereikbaar via de PRESETS-encoder.

De PRESETS-encoder doorloopt de twaalf fabriekspatches, de vier gebruikersslots en daarna de INIT-werkbuffer. Op het scherm worden fabriekspatches genummerd weergegeven, gebruikersslots als U1–U4 en de werkbuffer als INIT.

## Opslaan

- SAVE op een geselecteerd gebruikersslot bewaart in dat slot.
- SAVE op een fabriekspatch of INIT kopieert de huidige bewerkte patch naar het eerste lege gebruikersslot.
- Als alle vier slots gevuld zijn, weigert SAVE de actie. Er wordt niets automatisch overschreven.
- Een beschadigd gebruikersslot wordt als fout gemarkeerd en wordt niet stilzwijgend als leeg behandeld of overschreven.
- Factory-patchbestanden blijven onveranderd; gebruikerskopieën krijgen een eigen slot-ID.

## Bestaande browseropslag

De vroegere opslagvorm `m55.user.<patch-id>` wordt niet langer gebruikt om factory-patches te overschrijven. Bestaande waarden onder die oude sleutels worden door deze wijziging niet verwijderd, maar ook niet automatisch in de vier nieuwe slots geïmporteerd. Zo worden bestaande gegevens niet stilzwijgend vernietigd of als factory-patch geladen.

## Validatie

`tests/patch_bank.test.js` controleert de 12+4+INIT-indeling, lege slots, kopiëren van factory naar user, gericht overschrijven van een geselecteerd userslot, weigeren bij volle opslag en bescherming tegen corrupte slotdata.