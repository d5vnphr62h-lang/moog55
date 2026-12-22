from __future__ import annotations
import math
from enum import Enum
class Coupler904CError(ValueError):
    def __init__(self,code:str,message:str)->None: super().__init__(message); self.code=code
class Coupler904CMode(Enum):
    BANDPASS="bandpass"
    BANDREJECT="bandreject"
class Coupler904C:
    def __init__(self,mode:Coupler904CMode=Coupler904CMode.BANDPASS)->None:
        if not isinstance(mode,Coupler904CMode): raise Coupler904CError("invalid_mode",f"Onbekende modus: {mode!r}")
        self.mode=mode
    def combine_parallel(self,y_lp:float,y_hp:float)->float:
        if not (math.isfinite(y_lp) and math.isfinite(y_hp)): raise Coupler904CError("invalid_input","Ingangen moeten eindig zijn.")
        if self.mode==Coupler904CMode.BANDPASS: return y_hp
        out=0.5*(y_lp+y_hp)
        if not math.isfinite(out): raise Coupler904CError("numeric_overflow","Som liep over in 904C.")
        return out
