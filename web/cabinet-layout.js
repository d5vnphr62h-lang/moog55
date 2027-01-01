/* Source-backed 1974 System 55 physical cabinet inventory.
 * Physical positions are separate from software engine IDs. A null engineId means informational only.
 * Source: docs/architecture/SYSTEM55_HISTORICAL_INVENTORY_1974.md
 */
const M55_SYSTEM55_1974_LAYOUT = Object.freeze([
  {slot:"A",model:"914",name:"FIXED FILTER BANK",row:1,col:1,span:2,engineId:null},
  {slot:"B",model:"904B",name:"HIGH-PASS FILTER",row:1,col:3,engineId:null},
  {slot:"C",model:"904A",name:"LOW-PASS FILTER",row:1,col:4,engineId:"VCF"},
  {slot:"D",model:"992",name:"CONTROL VOLTAGES",row:1,col:5,engineId:null},
  {slot:"E",model:"902",name:"VCA 1 / 5",row:1,col:6,engineId:"VCA",engineNote:"One software VCA path; four other physical 902s are not modelled."},
  {slot:"F",model:"902",name:"VCA 2 / 5",row:1,col:7,engineId:null},
  {slot:"G",model:"911",name:"ENVELOPE 1 / 5",row:1,col:8,engineId:"EG",engineNote:"ADSR software abstraction, not verified 911 circuit."},
  {slot:"H",model:"911",name:"ENVELOPE 2 / 5",row:1,col:9,engineId:null},
  {slot:"I",model:"—",name:"BLANK PANEL",row:1,col:10,blank:true,engineId:null},
  {slot:"J",model:"902",name:"VCA 3 / 5",row:1,col:11,engineId:null},
  {slot:"K",model:"902",name:"VCA 4 / 5",row:1,col:12,engineId:null},
  {slot:"L",model:"902",name:"VCA 5 / 5",row:1,col:13,engineId:null},
  {slot:"M",model:"993",name:"TRIGGER / ENVELOPE",row:1,col:14,engineId:null},
  {slot:"N",model:"911",name:"ENVELOPE 3 / 5",row:1,col:15,engineId:null},
  {slot:"O",model:"911A",name:"DUAL TRIGGER DELAY",row:1,col:16,engineId:null},
  {slot:"P",model:"911",name:"ENVELOPE 4 / 5",row:1,col:17,engineId:null},
  {slot:"Q",model:"911",name:"ENVELOPE 5 / 5",row:1,col:18,engineId:null},

  {slot:"R",model:"921A",name:"OSCILLATOR DRIVER 1",row:2,col:1,engineId:null},
  {slot:"S",model:"921B",name:"VCO 1 / BANK 1",row:2,col:2,engineId:"VCO1"},
  {slot:"T",model:"921B",name:"VCO 2 / BANK 1",row:2,col:3,engineId:"VCO2"},
  {slot:"U",model:"921B",name:"VCO 3 / BANK 1",row:2,col:4,engineId:"VCO3"},
  {slot:"V",model:"921A",name:"OSCILLATOR DRIVER 2",row:2,col:5,engineId:null},
  {slot:"W",model:"921B",name:"VCO 1 / BANK 2",row:2,col:6,engineId:null},
  {slot:"X",model:"921B",name:"VCO 2 / BANK 2",row:2,col:7,engineId:null},
  {slot:"Y",model:"921B",name:"VCO 3 / BANK 2",row:2,col:8,engineId:null},
  {slot:"Z",model:"921",name:"VCO / LFO",row:2,col:9,engineId:"LFO",engineNote:"Low-frequency software abstraction only; not a full 921 model."},
  {slot:"AA",model:"995",name:"ATTENUATOR PANEL",row:2,col:10,engineId:null},
  {slot:"BB",model:"903A",name:"RANDOM NOISE",row:2,col:11,engineId:"NOISE"},
  {slot:"CC",model:"994",name:"DUAL MULTIPLES",row:2,col:12,engineId:null},
  {slot:"DD",model:"960",name:"SEQUENTIAL CONTROLLER",row:2,col:13,engineId:"S960",engineNote:"Software sequencer mapping; full physical control parity not established."},
  {slot:"EE",model:"962",name:"SEQUENTIAL SWITCH",row:2,col:14,engineId:null},

  {slot:"FF",model:"CONSOLE 3",name:"CONSOLE PANEL #3",row:3,col:1,span:2,engineId:null},
  {slot:"GG",model:"CONSOLE 3",name:"CONSOLE PANEL #3",row:3,col:3,span:2,engineId:null},
  {slot:"HH",model:"CONSOLE 3",name:"CONSOLE PANEL #3",row:3,col:5,span:2,engineId:null},
  {slot:"II",model:"961",name:"INTERFACE",row:3,col:7,span:2,engineId:null},
  {slot:"JJ",model:"CONSOLE 2",name:"CONSOLE PANEL #2",row:3,col:9,span:3,engineId:null},
  {slot:"KK",model:"CONSOLE 8",name:"CONSOLE PANEL #8",row:3,col:12,span:3,engineId:null}
]);
if (typeof window !== "undefined") window.M55_SYSTEM55_1974_LAYOUT = M55_SYSTEM55_1974_LAYOUT;
if (typeof module !== "undefined" && module.exports) module.exports = M55_SYSTEM55_1974_LAYOUT;
