/* SPDX-License-Identifier: MPL-2.0
 * Copyright (C) 2026 M55 Pocket contributors
 * Independently authored RemoteFM1 panel-protocol adapter.
 */
(function(root){
  'use strict';
  const KEY_CH=16, PANEL_CH=15, KEY_FIRST=53, KEY_LAST=79;
  const BUTTONS=['OCT-','OCT+','FX','SEL','ENV','LFO','EDIT','GLO','HOME','SAVE','ARP','SEQ','PLAY','REC'];
  function decode(bytes,state){
    state=state||{};
    const d=Array.from(bytes||[]);
    if(!d.length||d.some(x=>!Number.isInteger(x)||x<0||x>255)) return {type:'invalid',reason:'byte'};
    const status=d[0], command=status&0xf0, channel=(status&15)+1;
    if(status<0x80||status>=0xf0) return {type:'ignored',reason:'status'};
    const length=(command===0xc0||command===0xd0)?2:3;
    if(d.length!==length) return {type:'invalid',reason:'length'};
    for(let i=1;i<d.length;i++) if(d[i]>127) return {type:'invalid',reason:'data-byte'};
    const a=d[1], b=d[2]||0;
    if((command===0x90||command===0x80)&&channel===KEY_CH&&a>=KEY_FIRST&&a<=KEY_LAST){
      const on=command===0x90&&b>0;
      return {type:'key',on,note:a,key:a-KEY_FIRST,velocity:on?b:0};
    }
    if(command===0xa0&&channel===KEY_CH&&a>=KEY_FIRST&&a<=KEY_LAST)
      return {type:'poly-aftertouch',note:a,key:a-KEY_FIRST,pressure:b};
    if((command===0x90||command===0x80)&&channel===PANEL_CH&&a<BUTTONS.length){
      const on=command===0x90&&b>0;
      return {type:'button',on,index:a,name:BUTTONS[a]};
    }
    if(command===0xb0&&channel===PANEL_CH){
      if(a>=16&&a<=22){
        const delta=b-64;
        return delta===0?{type:'ignored',reason:'zero-encoder-delta'}:
          {type:'encoder',index:a-16,cc:a,delta};
      }
      if(a===7){state.masterMsb=b;return {type:'master-pending',msb:b};}
      if(a===39){
        if(!Number.isInteger(state.masterMsb)) return {type:'ignored',reason:'master-lsb-without-msb'};
        const v14=(state.masterMsb<<7)|b;
        state.masterMsb=null;
        const adc=v14>>4;
        return {type:'master',v14,adc,value:adc/1023};
      }
    }
    return {type:'ignored',reason:'not-panel-message'};
  }
  root.RemoteFM1Panel={decode,BUTTONS:BUTTONS.slice(),KEY_FIRST,KEY_LAST,KEY_CH,PANEL_CH};
  if(typeof module!=='undefined'&&module.exports) module.exports=root.RemoteFM1Panel;
})(typeof globalThis!=='undefined'?globalThis:this);
