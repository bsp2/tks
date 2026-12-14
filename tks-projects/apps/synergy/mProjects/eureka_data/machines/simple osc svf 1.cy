id sine_lofi

# constant args
arg a_flt_env_ms 200 10 500

# declare param p_amp and mod m_amp
modparam amp        0.5
modparam m_pw       0.5
modparam vsync      0.5
modparam m_flt_freq 0.5
modparam m_flt_env  0.5
modparam m_flt_res  0.5

var v_vsync;

curve 0 flt_env

<prepare:
  $m_vsync
  fma 15 1
  sto v_vsync

<out:
  #sin
  #sin vsync=$v_vsync
  #tri ph=0.25
  pul w=$m_pw vsync=$v_vsync
  #saw vsync=$v_vsync
  * 0.25
  svf r=$m_flt_res mode=lpf
    f:
      $m_flt_freq
      + rmp ms=$a_flt_env_ms s=0 e=1
        lut flt_env lin=1 clamp=1
        * $m_flt_env
      clp 1 0
      p2s
  * 2
  * $m_amp
    * 2
  clp
