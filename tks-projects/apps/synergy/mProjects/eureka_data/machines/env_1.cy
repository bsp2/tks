id env_1

modparam ad 0.5 0 1
modparam s 0.5
modparam r 0.5

mod m_gate

curve 0 env

var v_ad
var v_s
var v_r

<prepare:
  $m_ad
  clp 1 0
  pow 3
  sto v_ad

  $m_s
  sto v_s

  $m_r
  clp 1 0
  pow 3
  sto v_r

<out:
  sin
  * $m_gate
    env ad=$v_ad s=$v_s r=$v_r scl=0.001
      lut env lin=1 clamp=1
  clp
