id env_5_cv
cat env
oversample 4

modparam ad 0.5 0 1
modparam s 0.5
modparam r 0.5
modparam scl 0.5
mod m_gate
modparam exp

curve 0 env

var v_ad  smooth=1
var v_s   smooth=1
var v_r   smooth=1
var v_scl smooth=1

<prepare:
  $m_ad
  clp 1 0
  pow 3
  fma 0.3 0.0001
  sto v_ad

  $m_s
  sto v_s

  $m_r
  clp 1 0
  pow 3
  fma 0.3 0.0001
  sto v_r

  $m_scl
  clp 1 0
  pow 3
  fma 0.001 0.0005
  #kbd mode=2 amt=1
  sto v_scl

<out:
  $m_gate # gate
  env ad=$v_ad s=$v_s r=$v_r scl=$v_scl
    lut env lin=1 clamp=1
    pow
     e:
      $m_exp
      clp 1 0
      pow 3
      fma 10 1
  # slw 0.05 0.1
