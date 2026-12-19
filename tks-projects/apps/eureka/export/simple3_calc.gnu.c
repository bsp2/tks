// auto-generated on 20261215-211058

#define tmp_i _sine_0__tmp_i
#define tmp2_i _sine_0__tmp2_i
short _sine_0__tmp_i;
short _sine_0__tmp2_i;
#define loop(x)  for(unsigned short i = 0u; i < (x); i++)
#define clamp(a,b,c) (((a)<(b))?(b):(((a)>(c))?(c):(a)))

#ifdef AMIGA
static inline int mulsw(short b,short c) {
   int a;
   asm("mulsw %2,%0":"=d"(a): "0"(c),"d"(b): "cc");
   return a;
}
#else
static inline int mulsw(short b,short c) {
  return b * c;
}
#endif // AMIGA
#define Dmulsw_shr(A,B) (mulsw(A, B) >> 11)

extern short cycle_sine_tbl_i[16384];
extern short cycle_xfade_buf[4096];


//  sample_rate: 48000
//    note_freq: 261.63
//      #frames: 24000


short var_x_sine_0_ = 0;
short tmp2_sin_speed__sine_0_;
int tmp4_rmp_cur;
short tmp5_rmp_step__sine_0_;
void calc_sine_0_(char *_d) {
   short tmp3;
   short tmp1_sin_phase = 0;
   int tmp4_rmp_cur;
   // start=1 end=0 #frames=24000:
   
   tmp2_sin_speed__sine_0_ = 89;
   tmp5_rmp_step__sine_0_ = -10;
   tmp1_sin_phase = 0;
   tmp4_rmp_cur = 262144;
   unsigned short smpIdx = 0;
   unsigned short outIdx = 0;
   loop(24000)
   {
      short out = 0;
      
      // ========
      // ======== lane "out" modIdx=0 modString=sin
      // ========
      
      // -- mod="sin" dstVar=out
      tmp3/*sin_tmp*/ = (tmp1_sin_phase);
      tmp3/*sin_tmp*/ = tmp3/*sin_tmp*/ & 0x3FFF;
      out = cycle_sine_tbl_i[tmp3/*sin_tmp*/];
      tmp1_sin_phase = (tmp1_sin_phase + tmp2_sin_speed__sine_0_) & 0x3FFF;
      
      // -- mod="rmp" dstVar=out
      tmp3/*seq*/ = out;
      tmp3/*seq*/ = (tmp4_rmp_cur >> (18-11));
      tmp4_rmp_cur += tmp5_rmp_step__sine_0_;
      if(tmp4_rmp_cur < 0) tmp4_rmp_cur = 0;
      out = Dmulsw_shr(out, tmp3/*seq*/);
      
      // -- mod="$P_AMP" dstVar=out
      out = Dmulsw_shr(out, 1433);
      
      // -- mod="clp" dstVar=out
      if(out > 2045) out = 2045;
      else if(out < -2045) out = -2045;
      

      _d[outIdx++] = (char)(out >> (11-7));
   } /* end loop frames */
} /* end calc() */


//  sample_rate: 44100
//    note_freq: 261.63
//      #frames: 4000
//        xfade: 100

short curve_0_cycle_bd_sat_b_0_bd[16] = {
2048, 554, 220, 100, 51, 35, 33, 37, 43, 48, 50, 49, 44, 34, 19, 0, };
short curve_3_cycle_bd_sat_b_0_bd[32] = {
2048, 1746, 1533, 1375, 1255, 1163, 1093, 1040, 1002, 976, 960, 952, 952, 958, 969, 985, 1005, 1028, 1053, 1081, 1110, 1141, 1172, 1202, 1233, 1262, 1289, 1314, 1335, 1352, 1363, 1368, 
};
short curve_4_cycle_bd_sat_b_0_bd[32] = {
-2023, -1883, -1744, -1605, -1467, -1330, -1193, -1058, -924, -792, -661, -533, -407, -283, -161, -39, 85, 219, 359, 502, 643, 783, 919, 1052, 1183, 1312, 1438, 1563, 1686, 1808, 1928, 2047, 
};

short var_x_cycle_bd_sat_b_0_bd = 0;
int tmp4_rmp_cur;
short tmp5_rmp_step__cycle_bd_sat_b_0_bd;
int tmp6_rmp_cur;
short tmp7_rmp_step__cycle_bd_sat_b_0_bd;
int tmp11_nos_seed1__cycle_bd_sat_b_0_bd;
int tmp12_nos_seed2__cycle_bd_sat_b_0_bd;
int tmp13_rmp_cur;
short tmp14_rmp_step__cycle_bd_sat_b_0_bd;
void calc_cycle_bd_sat_b_0_bd(char *_d) {
   short tmp2;
   short tmp3;
   short tmp8;
   short tmp9;
   short tmp1_sin_phase = 0;
   int tmp4_rmp_cur;
   // start=0 end=0.91 #frames=1380.1:
   int tmp6_rmp_cur;
   // start=0 end=0.93 #frames=8093.53:
   short tmp10_box_last = 0;
   int tmp13_rmp_cur;
   // start=1 end=0 #frames=259.744:
   
   tmp5_rmp_step__cycle_bd_sat_b_0_bd = 172;
   tmp7_rmp_step__cycle_bd_sat_b_0_bd = 30;
   tmp11_nos_seed1__cycle_bd_sat_b_0_bd = 1033877898;
   tmp12_nos_seed2__cycle_bd_sat_b_0_bd = 1033877898;
   tmp14_rmp_step__cycle_bd_sat_b_0_bd = -1009;
   tmp1_sin_phase = 0;
   tmp4_rmp_cur = 0;
   tmp6_rmp_cur = 0;
   tmp10_box_last = 0;
   tmp13_rmp_cur = 262144;
   unsigned short smpIdx = 0;
   unsigned short outIdx = 0;
   unsigned short xfadeCaptureLeft = 100;
   unsigned short xfadeReadIdx = 0;
   short xfadeCur = 0;
   unsigned short xfadeCaptureIdx = 0;
   loop(4000)
   {
      short out = 0;
      
      // ========
      // ======== lane "out" modIdx=0 modString=int
      // ========
      
      // -- mod="int" dstVar=out
      
      // -- mod="sin" dstVar=out
      
      // ---- mod="sin" input "freq" seq 1/1
      
      // -- mod="rmp" dstVar=tmp3/*sin_freq*/
      tmp3/*sin_freq*/ = (tmp4_rmp_cur >> (18-11));
      tmp4_rmp_cur += tmp5_rmp_step__cycle_bd_sat_b_0_bd;
      if(tmp4_rmp_cur > 238551) tmp4_rmp_cur = 238551;
      
      // -- mod="lut" dstVar=tmp3/*sin_freq*/
      tmp_i = (tmp3/*sin_freq*/ >> 7);
      tmp3/*sin_freq*/ = curve_0_cycle_bd_sat_b_0_bd[tmp_i & 15];
      
      // -- mod="$SIN_FREQ_RNG" dstVar=tmp3/*sin_freq*/
      tmp3/*sin_freq*/ = Dmulsw_shr(tmp3/*sin_freq*/, 2504);
      
      // -- mod="1" dstVar=tmp3/*sin_freq*/
      tmp3/*sin_freq*/ += 2048;
      tmp2/*sin_speed*/ = Dmulsw_shr(97, tmp3/*sin_freq*/);
      tmp3/*sin_tmp*/ = (tmp1_sin_phase);
      tmp3/*sin_tmp*/ = tmp3/*sin_tmp*/ & 0x3FFF;
      out = cycle_sine_tbl_i[tmp3/*sin_tmp*/];
      tmp1_sin_phase = (tmp1_sin_phase + tmp2/*sin_speed*/) & 0x3FFF;
      
      // -- mod="rmp" dstVar=out
      tmp2/*seq*/ = out;
      tmp2/*seq*/ = (tmp6_rmp_cur >> (18-11));
      tmp6_rmp_cur += tmp7_rmp_step__cycle_bd_sat_b_0_bd;
      if(tmp6_rmp_cur > 243793) tmp6_rmp_cur = 243793;
      
      // -- mod="lut" dstVar=tmp2/*seq*/
      tmp3/*lut_idx*/ = (tmp2/*seq*/ >> 6);
      tmp8/*lut_frac*/ = (tmp2/*seq*/ & 63);
      tmp2/*seq*/ = curve_3_cycle_bd_sat_b_0_bd[tmp3/*lut_idx*/ & 31];
      tmp9/*lut_r*/ = curve_3_cycle_bd_sat_b_0_bd[(tmp3/*lut_idx*/ + 1) & 31];
      tmp2/*seq*/ += mulsw((short)(tmp9/*lut_r*/ - tmp2/*seq*/), tmp8/*lut_frac*/) >> 6;
      out = Dmulsw_shr(out, tmp2/*seq*/);
      
      // -- mod="$SIN_DRIVE" dstVar=out
      out = Dmulsw_shr(out, 4108);
      
      // -- mod="0.25" dstVar=out
      out = out >> 2;
      
      // -- mod="0.5" dstVar=out
      out += 1024;
      
      // -- mod="lut" dstVar=out
      tmp2/*lut_idx*/ = (out >> 6);
      tmp3/*lut_frac*/ = (out & 63);
      out = curve_4_cycle_bd_sat_b_0_bd[tmp2/*lut_idx*/ & 31];
      tmp8/*lut_r*/ = curve_4_cycle_bd_sat_b_0_bd[(tmp2/*lut_idx*/ + 1) & 31];
      out += mulsw((short)(tmp8/*lut_r*/ - out), tmp3/*lut_frac*/) >> 6;
      
      // -- mod="clp" dstVar=out
      if(out > 2045) out = 2045;
      else if(out < -2045) out = -2045;
      
      // -- mod="box" dstVar=out
      out = tmp10_box_last + (mulsw(((short)(out - tmp10_box_last)), 24607) >> 15);
      tmp10_box_last = out;
      
      // -- mod="$SIN_AMP" dstVar=out
      out = Dmulsw_shr(out, 1753);
      
      // -- mod="nos" dstVar=out
      tmp2/*seq*/ = out;
      tmp3/*nos_fb*/ = tmp11_nos_seed1__cycle_bd_sat_b_0_bd & 1;
      tmp11_nos_seed1__cycle_bd_sat_b_0_bd >>= 1;
      if(0 != tmp3/*nos_fb*/)
          tmp11_nos_seed1__cycle_bd_sat_b_0_bd ^= 0xB4BCD35C;
      tmp3/*nos_fb*/ = tmp12_nos_seed2__cycle_bd_sat_b_0_bd & 1;
      tmp12_nos_seed2__cycle_bd_sat_b_0_bd >>= 1;
      if(0 != tmp3/*nos_fb*/)
          tmp12_nos_seed2__cycle_bd_sat_b_0_bd ^= 0x7A5BC2E3;
      tmp2/*seq*/ = ((((tmp11_nos_seed1__cycle_bd_sat_b_0_bd ^ tmp12_nos_seed2__cycle_bd_sat_b_0_bd) ) & 0xFFF) - 0x800);
      
      // -- mod="rmp" dstVar=tmp2/*seq*/
      tmp3/*seq*/ = tmp2/*seq*/;
      tmp3/*seq*/ = (tmp13_rmp_cur >> (18-11));
      tmp13_rmp_cur += tmp14_rmp_step__cycle_bd_sat_b_0_bd;
      if(tmp13_rmp_cur < 0) tmp13_rmp_cur = 0;
      tmp2/*seq*/ = Dmulsw_shr(tmp2/*seq*/, tmp3/*seq*/);
      
      // -- mod="$NOS_LVL" dstVar=tmp2/*seq*/
      tmp2/*seq*/ = Dmulsw_shr(tmp2/*seq*/, 47);
      out += tmp2/*seq*/;
      
      // -- mod="clp" dstVar=out
      if(out > 2045) out = 2045;
      else if(out < -2045) out = -2045;
      
      // ------ xfade (100 frames) -----
      if(outIdx >= 3400)
      {
         if(xfadeCaptureLeft > 0)
         {
            cycle_xfade_buf[xfadeCaptureIdx++] = out;
            xfadeCaptureLeft--;
         }
         else if(outIdx >= 3900)
         {
            out += mulsw((short)(cycle_xfade_buf[xfadeReadIdx++] - out), xfadeCur) >> 14;
            xfadeCur += 163;
         }
      }
      

      _d[outIdx++] = (char)(out >> (11-7));
   } /* end loop frames */
} /* end calc() */


//  sample_rate: 48000
//    note_freq: 261.63
//      #frames: 24000

short curve_0_fm_choir_1_cycle_export_1b_0_[256] = {
2, 48, 93, 139, 185, 230, 276, 322, 368, 413, 459, 505, 550, 596, 642, 688, 733, 779, 825, 870, 916, 962, 1007, 1053, 1098, 1144, 1189, 1234, 1279, 1325, 1369, 1414, 
1457, 1498, 1537, 1571, 1603, 1633, 1665, 1699, 1734, 1769, 1801, 1831, 1857, 1879, 1897, 1912, 1927, 1945, 1965, 1982, 1996, 2006, 2014, 2020, 2025, 2028, 2031, 2034, 2038, 2042, 2045, 2046, 
2046, 2047, 2040, 2036, 2032, 2028, 2023, 2017, 2010, 2000, 1988, 1975, 1958, 1940, 1921, 1901, 1880, 1858, 1836, 1813, 1790, 1766, 1742, 1718, 1692, 1666, 1639, 1612, 1583, 1552, 1513, 1471, 
1428, 1384, 1340, 1296, 1251, 1207, 1162, 1117, 1072, 1027, 982, 937, 892, 847, 801, 756, 711, 666, 620, 575, 530, 484, 439, 393, 348, 303, 257, 212, 166, 121, 76, 30, 
-14, -60, -105, -151, -196, -241, -287, -332, -377, -423, -468, -513, -559, -604, -649, -694, -740, -785, -830, -875, -920, -965, -1010, -1055, -1099, -1144, -1188, -1233, -1277, -1321, -1364, -1407, 
-1450, -1490, -1530, -1567, -1604, -1638, -1672, -1704, -1734, -1763, -1791, -1817, -1842, -1865, -1887, -1907, -1927, -1944, -1960, -1975, -1989, -2001, -2012, -2021, -2029, -2036, -2041, -2045, -2048, -2049, -2049, -2047, 
-2045, -2043, -2040, -2038, -2035, -2032, -2029, -2025, -2019, -2007, -1990, -1974, -1958, -1944, -1928, -1911, -1893, -1874, -1855, -1834, -1812, -1788, -1764, -1738, -1711, -1682, -1652, -1621, -1587, -1552, -1515, -1476, 
-1434, -1392, -1348, -1304, -1259, -1213, -1168, -1122, -1075, -1029, -982, -935, -888, -841, -794, -747, -699, -652, -605, -557, -510, -462, -415, -368, -320, -273, -226, -179, -133, -87, -41, 2, 
};
short curve_1_fm_choir_1_cycle_export_1b_0_[256] = {
2048, 2048, 2049, 2050, 2050, 2051, 2052, 2052, 2053, 2054, 2054, 2055, 2056, 2056, 2057, 2058, 2058, 2059, 2060, 2060, 2061, 2062, 2062, 2063, 2064, 2065, 2065, 2066, 2067, 2067, 2068, 2069, 
2069, 2070, 2071, 2071, 2072, 2073, 2073, 2074, 2075, 2075, 2076, 2077, 2077, 2078, 2079, 2079, 2080, 2081, 2082, 2082, 2083, 2084, 2084, 2085, 2086, 2086, 2087, 2088, 2088, 2089, 2090, 2090, 
2091, 2092, 2092, 2093, 2094, 2094, 2095, 2096, 2096, 2097, 2098, 2099, 2099, 2100, 2101, 2101, 2102, 2103, 2103, 2104, 2105, 2105, 2106, 2107, 2107, 2108, 2109, 2108, 2108, 2108, 2107, 2107, 
2107, 2106, 2106, 2105, 2105, 2105, 2104, 2104, 2104, 2103, 2103, 2102, 2102, 2102, 2101, 2101, 2101, 2100, 2100, 2100, 2099, 2099, 2098, 2098, 2098, 2097, 2097, 2097, 2096, 2096, 2095, 2095, 
2095, 2094, 2094, 2094, 2093, 2093, 2093, 2092, 2092, 2091, 2091, 2091, 2090, 2090, 2090, 2089, 2089, 2088, 2088, 2088, 2087, 2087, 2087, 2086, 2086, 2086, 2085, 2085, 2084, 2084, 2084, 2083, 
2083, 2083, 2082, 2082, 2081, 2081, 2081, 2080, 2080, 2080, 2079, 2079, 2079, 2078, 2078, 2077, 2077, 2077, 2076, 2076, 2076, 2075, 2075, 2074, 2074, 2074, 2073, 2073, 2073, 2072, 2072, 2072, 
2071, 2071, 2070, 2070, 2070, 2069, 2069, 2069, 2068, 2068, 2067, 2067, 2067, 2066, 2066, 2066, 2065, 2065, 2065, 2064, 2064, 2063, 2063, 2063, 2062, 2062, 2062, 2061, 2061, 2060, 2060, 2060, 
2059, 2059, 2059, 2058, 2058, 2058, 2057, 2057, 2056, 2056, 2056, 2055, 2055, 2055, 2054, 2054, 2053, 2053, 2053, 2052, 2052, 2052, 2051, 2051, 2051, 2050, 2050, 2049, 2049, 2049, 2048, 2048, 
};
short curve_2_fm_choir_1_cycle_export_1b_0_[256] = {
0, 30, 60, 91, 121, 152, 182, 213, 243, 274, 304, 335, 365, 396, 426, 457, 487, 518, 548, 579, 609, 640, 671, 701, 732, 762, 793, 823, 854, 884, 915, 945, 
976, 1006, 1037, 1067, 1098, 1128, 1159, 1189, 1220, 1250, 1281, 1311, 1342, 1372, 1403, 1433, 1463, 1494, 1524, 1555, 1585, 1616, 1646, 1676, 1707, 1737, 1768, 1798, 1828, 1859, 1889, 1919, 
1949, 1979, 2010, 2039, 2034, 2030, 2026, 2022, 2018, 2014, 2010, 2006, 2003, 1999, 1996, 1992, 1988, 1985, 1981, 1978, 1975, 1971, 1968, 1964, 1961, 1957, 1954, 1951, 1947, 1944, 1941, 1937, 
1934, 1931, 1927, 1924, 1921, 1917, 1914, 1911, 1907, 1904, 1901, 1898, 1894, 1891, 1888, 1885, 1881, 1878, 1875, 1872, 1868, 1865, 1862, 1859, 1855, 1852, 1849, 1846, 1843, 1839, 1836, 1833, 
1830, 1827, 1823, 1820, 1817, 1814, 1811, 1807, 1804, 1801, 1798, 1795, 1791, 1788, 1785, 1782, 1779, 1776, 1772, 1769, 1766, 1763, 1760, 1756, 1753, 1750, 1747, 1744, 1741, 1737, 1734, 1731, 
1728, 1725, 1722, 1718, 1715, 1712, 1709, 1706, 1703, 1699, 1696, 1693, 1690, 1687, 1684, 1680, 1677, 1674, 1671, 1668, 1665, 1661, 1658, 1655, 1652, 1649, 1645, 1642, 1639, 1636, 1633, 1629, 
1626, 1623, 1620, 1616, 1613, 1610, 1606, 1603, 1599, 1595, 1591, 1588, 1584, 1580, 1577, 1573, 1570, 1567, 1563, 1560, 1557, 1554, 1550, 1547, 1544, 1541, 1538, 1535, 1532, 1529, 1526, 1522, 
1519, 1516, 1513, 1509, 1506, 1503, 1499, 1496, 1493, 1489, 1486, 1482, 1479, 1476, 1472, 1469, 1466, 1462, 1459, 1456, 1452, 1449, 1445, 1442, 1439, 1435, 1432, 1429, 1425, 1422, 1418, 1415, 
};
short curve_3_fm_choir_1_cycle_export_1b_0_[256] = {
2, 48, 94, 140, 187, 233, 280, 326, 373, 420, 466, 513, 560, 606, 653, 699, 745, 792, 838, 884, 930, 975, 1021, 1066, 1111, 1156, 1200, 1244, 1288, 1331, 1373, 1414, 
1453, 1489, 1524, 1557, 1588, 1618, 1646, 1674, 1700, 1725, 1750, 1773, 1796, 1818, 1840, 1861, 1882, 1902, 1923, 1945, 1957, 1969, 1982, 1995, 2007, 2018, 2028, 2036, 2043, 2049, 2052, 2053, 
2051, 2047, 2041, 2036, 2031, 2026, 2020, 2014, 2008, 2001, 1993, 1984, 1974, 1964, 1952, 1939, 1925, 1910, 1894, 1876, 1856, 1834, 1810, 1784, 1755, 1723, 1687, 1647, 1601, 1548, 1494, 1442, 
1392, 1343, 1295, 1247, 1200, 1153, 1106, 1059, 1013, 967, 921, 875, 830, 784, 739, 693, 648, 603, 558, 513, 468, 423, 379, 334, 290, 245, 201, 156, 112, 68, 23, -20, 
-64, -108, -152, -196, -240, -284, -328, -372, -416, -459, -503, -547, -590, -634, -677, -721, -764, -808, -851, -894, -938, -981, -1024, -1067, -1110, -1153, -1196, -1238, -1281, -1324, -1366, -1408, 
-1450, -1491, -1531, -1571, -1609, -1647, -1683, -1718, -1751, -1781, -1809, -1833, -1854, -1873, -1890, -1909, -1929, -1946, -1960, -1971, -1981, -1990, -1997, -2004, -2009, -2014, -2018, -2021, -2024, -2025, -2026, -2025, 
-2024, -2022, -2019, -2015, -2011, -2006, -2001, -1995, -1989, -1982, -1975, -1967, -1958, -1943, -1921, -1901, -1881, -1861, -1840, -1819, -1798, -1775, -1752, -1727, -1702, -1675, -1647, -1617, -1585, -1552, -1515, -1476, 
-1434, -1392, -1348, -1304, -1259, -1214, -1168, -1123, -1077, -1030, -984, -937, -890, -843, -796, -749, -702, -655, -608, -560, -513, -466, -418, -371, -324, -276, -229, -182, -135, -89, -43, 2, 
};
short curve_4_fm_choir_1_cycle_export_1b_0_[256] = {
2048, 2048, 2049, 2050, 2050, 2051, 2052, 2052, 2053, 2053, 2054, 2055, 2055, 2056, 2057, 2057, 2058, 2059, 2059, 2060, 2060, 2061, 2062, 2062, 2063, 2064, 2064, 2065, 2066, 2066, 2067, 2068, 
2068, 2069, 2070, 2070, 2071, 2072, 2072, 2073, 2074, 2074, 2075, 2076, 2076, 2077, 2077, 2078, 2079, 2079, 2080, 2081, 2081, 2082, 2083, 2083, 2084, 2085, 2085, 2086, 2087, 2087, 2088, 2088, 
2089, 2090, 2090, 2091, 2092, 2092, 2093, 2094, 2094, 2095, 2096, 2096, 2097, 2098, 2098, 2099, 2100, 2100, 2101, 2102, 2102, 2103, 2104, 2104, 2105, 2106, 2106, 2107, 2108, 2108, 2109, 2110, 
2110, 2109, 2109, 2109, 2108, 2108, 2107, 2107, 2107, 2106, 2106, 2105, 2105, 2105, 2104, 2104, 2103, 2103, 2103, 2102, 2102, 2102, 2101, 2101, 2101, 2100, 2100, 2099, 2099, 2099, 2098, 2098, 
2097, 2097, 2097, 2096, 2096, 2095, 2095, 2095, 2094, 2094, 2093, 2093, 2093, 2092, 2092, 2091, 2091, 2091, 2090, 2090, 2089, 2089, 2089, 2088, 2088, 2087, 2087, 2087, 2086, 2086, 2086, 2085, 
2085, 2084, 2084, 2084, 2083, 2083, 2082, 2082, 2082, 2081, 2081, 2080, 2080, 2080, 2079, 2079, 2078, 2078, 2078, 2077, 2077, 2077, 2076, 2076, 2075, 2075, 2075, 2074, 2074, 2073, 2073, 2073, 
2072, 2072, 2071, 2071, 2071, 2070, 2070, 2069, 2069, 2069, 2068, 2068, 2068, 2067, 2067, 2067, 2066, 2066, 2065, 2065, 2065, 2064, 2064, 2063, 2063, 2063, 2062, 2062, 2061, 2061, 2061, 2060, 
2060, 2060, 2059, 2059, 2058, 2058, 2058, 2057, 2057, 2056, 2056, 2056, 2055, 2055, 2054, 2054, 2054, 2053, 2053, 2053, 2052, 2052, 2051, 2051, 2051, 2050, 2050, 2049, 2049, 2049, 2048, 2048, 
};
short curve_5_fm_choir_1_cycle_export_1b_0_[256] = {
0, 30, 61, 91, 122, 153, 184, 215, 247, 278, 309, 340, 372, 403, 434, 466, 497, 529, 560, 592, 624, 655, 687, 718, 750, 782, 813, 845, 877, 908, 940, 972, 
1003, 1035, 1067, 1099, 1130, 1162, 1194, 1226, 1257, 1289, 1321, 1352, 1384, 1416, 1448, 1479, 1511, 1542, 1574, 1606, 1637, 1669, 1700, 1732, 1763, 1794, 1826, 1857, 1888, 1919, 1949, 1979, 
2002, 2026, 2048, 2045, 2048, 2047, 2045, 2042, 2039, 2037, 2034, 2031, 2028, 2025, 2022, 2018, 2015, 2012, 2009, 2006, 2002, 1999, 1996, 1993, 1989, 1986, 1983, 1979, 1976, 1973, 1969, 1966, 
1963, 1959, 1956, 1952, 1949, 1946, 1942, 1939, 1935, 1932, 1929, 1925, 1922, 1918, 1915, 1911, 1908, 1905, 1901, 1898, 1894, 1891, 1887, 1884, 1880, 1877, 1873, 1870, 1867, 1863, 1860, 1856, 
1853, 1849, 1846, 1842, 1839, 1835, 1832, 1828, 1825, 1821, 1818, 1814, 1811, 1807, 1804, 1800, 1797, 1793, 1790, 1786, 1783, 1779, 1775, 1772, 1768, 1765, 1761, 1758, 1754, 1751, 1747, 1744, 
1740, 1737, 1733, 1730, 1726, 1723, 1719, 1715, 1712, 1708, 1705, 1701, 1698, 1694, 1691, 1687, 1684, 1680, 1677, 1673, 1669, 1666, 1662, 1659, 1655, 1652, 1648, 1645, 1641, 1638, 1634, 1631, 
1627, 1624, 1620, 1616, 1613, 1609, 1606, 1603, 1599, 1596, 1593, 1590, 1586, 1583, 1580, 1576, 1573, 1570, 1566, 1563, 1559, 1556, 1552, 1549, 1545, 1542, 1539, 1535, 1532, 1529, 1526, 1522, 
1519, 1516, 1512, 1509, 1506, 1502, 1499, 1496, 1492, 1489, 1486, 1482, 1479, 1476, 1472, 1469, 1466, 1462, 1459, 1455, 1452, 1449, 1445, 1442, 1439, 1435, 1432, 1429, 1425, 1422, 1418, 1415, 
};
short curve_6_fm_choir_1_cycle_export_1b_0_[256] = {
-20, 49, 117, 185, 252, 318, 383, 446, 509, 571, 631, 691, 749, 806, 862, 917, 970, 1023, 1074, 1124, 1173, 1220, 1266, 1311, 1355, 1397, 1438, 1477, 1515, 1552, 1587, 1621, 
1653, 1684, 1713, 1741, 1767, 1792, 1815, 1836, 1856, 1875, 1892, 1907, 1921, 1933, 1944, 1953, 1961, 1967, 1972, 1976, 1979, 1980, 1981, 1981, 1980, 1979, 1978, 1974, 1966, 1956, 1943, 1929, 
1914, 1897, 1879, 1860, 1840, 1820, 1799, 1777, 1754, 1731, 1708, 1684, 1659, 1634, 1609, 1583, 1557, 1530, 1503, 1476, 1448, 1420, 1392, 1363, 1334, 1305, 1276, 1246, 1216, 1185, 1154, 1124, 
1092, 1061, 1029, 997, 964, 932, 899, 866, 832, 798, 764, 730, 695, 660, 624, 589, 552, 516, 479, 442, 405, 367, 328, 289, 250, 210, 170, 129, 88, 46, 3, -40, 
-83, -125, -166, -206, -246, -285, -323, -360, -397, -434, -470, -505, -540, -575, -609, -642, -676, -709, -741, -773, -805, -836, -867, -898, -929, -959, -989, -1018, -1047, -1076, -1105, -1133, 
-1162, -1189, -1217, -1244, -1271, -1298, -1324, -1350, -1376, -1402, -1427, -1452, -1477, -1501, -1525, -1549, -1572, -1595, -1618, -1640, -1662, -1684, -1705, -1726, -1747, -1766, -1786, -1805, -1823, -1841, -1858, -1874, 
-1890, -1905, -1918, -1931, -1942, -1951, -1958, -1963, -1965, -1965, -1964, -1964, -1964, -1963, -1961, -1959, -1955, -1950, -1943, -1935, -1926, -1914, -1901, -1886, -1869, -1851, -1831, -1808, -1785, -1759, -1731, -1702, 
-1671, -1638, -1604, -1568, -1531, -1491, -1451, -1409, -1365, -1320, -1273, -1225, -1176, -1125, -1074, -1020, -966, -910, -854, -796, -737, -677, -615, -553, -490, -426, -360, -294, -227, -159, -90, -20, 
};
short curve_7_fm_choir_1_cycle_export_1b_0_[256] = {
2048, 2048, 2049, 2050, 2050, 2051, 2052, 2052, 2053, 2054, 2054, 2055, 2056, 2056, 2057, 2058, 2058, 2059, 2060, 2060, 2061, 2062, 2062, 2063, 2064, 2064, 2065, 2066, 2066, 2067, 2068, 2068, 
2069, 2070, 2070, 2071, 2072, 2072, 2073, 2074, 2074, 2075, 2076, 2076, 2077, 2078, 2078, 2079, 2080, 2080, 2081, 2082, 2082, 2083, 2084, 2084, 2085, 2086, 2086, 2087, 2088, 2088, 2089, 2090, 
2090, 2091, 2092, 2092, 2093, 2094, 2095, 2095, 2096, 2097, 2097, 2098, 2099, 2099, 2100, 2101, 2101, 2102, 2103, 2103, 2104, 2105, 2105, 2106, 2107, 2107, 2107, 2107, 2106, 2106, 2105, 2105, 
2105, 2104, 2104, 2104, 2103, 2103, 2103, 2102, 2102, 2102, 2101, 2101, 2100, 2100, 2100, 2099, 2099, 2099, 2098, 2098, 2098, 2097, 2097, 2097, 2096, 2096, 2095, 2095, 2095, 2094, 2094, 2094, 
2093, 2093, 2093, 2092, 2092, 2092, 2091, 2091, 2090, 2090, 2090, 2089, 2089, 2089, 2088, 2088, 2088, 2087, 2087, 2087, 2086, 2086, 2085, 2085, 2085, 2084, 2084, 2084, 2083, 2083, 2083, 2082, 
2082, 2082, 2081, 2081, 2080, 2080, 2080, 2079, 2079, 2079, 2078, 2078, 2078, 2077, 2077, 2077, 2076, 2076, 2075, 2075, 2075, 2074, 2074, 2074, 2073, 2073, 2073, 2072, 2072, 2072, 2071, 2071, 
2070, 2070, 2070, 2069, 2069, 2069, 2068, 2068, 2068, 2067, 2067, 2067, 2066, 2066, 2065, 2065, 2065, 2064, 2064, 2064, 2063, 2063, 2063, 2062, 2062, 2062, 2061, 2061, 2060, 2060, 2060, 2059, 
2059, 2059, 2058, 2058, 2058, 2057, 2057, 2057, 2056, 2056, 2055, 2055, 2055, 2054, 2054, 2054, 2053, 2053, 2053, 2052, 2052, 2052, 2051, 2051, 2050, 2050, 2050, 2049, 2049, 2049, 2048, 2048, 
};
short curve_8_fm_choir_1_cycle_export_1b_0_[256] = {
0, 30, 60, 91, 121, 152, 182, 213, 243, 274, 304, 334, 365, 395, 426, 456, 487, 517, 548, 578, 608, 639, 669, 700, 730, 761, 791, 822, 852, 882, 913, 943, 
974, 1004, 1035, 1065, 1096, 1126, 1156, 1187, 1217, 1248, 1278, 1309, 1339, 1370, 1400, 1431, 1461, 1491, 1522, 1552, 1583, 1613, 1644, 1674, 1705, 1735, 1765, 1796, 1826, 1857, 1887, 1918, 
1948, 1979, 2009, 2039, 2046, 2043, 2039, 2036, 2033, 2029, 2026, 2023, 2019, 2016, 2013, 2009, 2006, 2003, 1999, 1996, 1993, 1989, 1986, 1983, 1979, 1976, 1973, 1969, 1966, 1963, 1958, 1953, 
1948, 1943, 1939, 1934, 1930, 1925, 1921, 1916, 1912, 1908, 1904, 1900, 1896, 1893, 1889, 1886, 1882, 1879, 1876, 1873, 1870, 1867, 1864, 1861, 1859, 1856, 1853, 1851, 1848, 1846, 1843, 1841, 
1838, 1835, 1833, 1830, 1827, 1825, 1822, 1819, 1816, 1813, 1810, 1807, 1804, 1801, 1797, 1794, 1791, 1788, 1784, 1781, 1778, 1774, 1771, 1767, 1764, 1760, 1757, 1753, 1750, 1746, 1742, 1739, 
1735, 1732, 1728, 1724, 1721, 1717, 1714, 1711, 1707, 1704, 1701, 1698, 1694, 1691, 1688, 1685, 1682, 1679, 1676, 1673, 1670, 1667, 1663, 1660, 1657, 1653, 1650, 1647, 1643, 1640, 1636, 1632, 
1629, 1625, 1622, 1618, 1614, 1611, 1607, 1603, 1599, 1596, 1592, 1588, 1585, 1581, 1578, 1575, 1571, 1568, 1564, 1561, 1558, 1554, 1551, 1548, 1544, 1541, 1538, 1535, 1531, 1528, 1525, 1521, 
1518, 1515, 1511, 1508, 1505, 1501, 1498, 1495, 1491, 1488, 1485, 1481, 1478, 1475, 1471, 1468, 1464, 1461, 1457, 1454, 1450, 1447, 1443, 1440, 1437, 1433, 1430, 1427, 1424, 1421, 1418, 1415, 
};

short var_x_fm_choir_1_cycle_export_1b_0_ = 0;
short var_v_env_rmp_fm_choir_1_cycle_export_1b_0_ = 0;
short var_v_o3_fm_choir_1_cycle_export_1b_0_ = 0;
short var_v_o2_fm_choir_1_cycle_export_1b_0_ = 0;
short var_v_o1_fm_choir_1_cycle_export_1b_0_ = 0;
int tmp1_rmp_cur;
short tmp2_rmp_step__fm_choir_1_cycle_export_1b_0_;
void calc_fm_choir_1_cycle_export_1b_0_(char *_d) {
   short tmp4;
   short tmp5;
   short tmp6;
   short tmp7;
   short tmp8;
   short tmp9;
   int tmp1_rmp_cur;
   // start=0 end=0.996094 #frames=24000:
   short tmp3_pha_phase = 0;
   short tmp10_pha_phase = 0;
   short tmp11_pha_phase = 0;
   short tmp12_hbx_last = 0;
   
   tmp2_rmp_step__fm_choir_1_cycle_export_1b_0_ = 10;
   tmp1_rmp_cur = 0;
   tmp3_pha_phase = 0;
   tmp10_pha_phase = 0;
   tmp11_pha_phase = 0;
   tmp12_hbx_last = 0;
   unsigned short smpIdx = 0;
   unsigned short outIdx = 0;
   short err = 0;
   loop(24000)
   {
      short out = 0;
      
      // ========
      // ======== lane "out" modIdx=0 modString=rmp
      // ========
      
      // -- mod="rmp" dstVar=out
      out = (tmp1_rmp_cur >> (18-11));
      tmp1_rmp_cur += tmp2_rmp_step__fm_choir_1_cycle_export_1b_0_;
      if(tmp1_rmp_cur > 261120) tmp1_rmp_cur = 261120;
      
      // -- mod="sto v_env_rmp" dstVar=out
      var_v_env_rmp_fm_choir_1_cycle_export_1b_0_ = out;
      
      // -- mod="pha" dstVar=out
      
      // ---- mod="pha" input "freq" seq 1/1
      
      // -- mod="$P_O3_RATIO" dstVar=tmp5/*pha_freq*/
      tmp5/*pha_freq*/ = 2058;
      
      // -- mod="$v_env_rmp" dstVar=tmp5/*pha_freq*/
      tmp6/*seq*/ = tmp5/*pha_freq*/;
      tmp6/*seq*/ = var_v_env_rmp_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="lut" dstVar=tmp6/*seq*/
      tmp7/*lut_idx*/ = (tmp6/*seq*/ >> 3);
      tmp8/*lut_frac*/ = (tmp6/*seq*/ & 7);
      tmp6/*seq*/ = curve_1_fm_choir_1_cycle_export_1b_0_[tmp7/*lut_idx*/ & 255];
      tmp9/*lut_r*/ = curve_1_fm_choir_1_cycle_export_1b_0_[(tmp7/*lut_idx*/ + 1) & 255];
      tmp6/*seq*/ += mulsw((short)(tmp9/*lut_r*/ - tmp6/*seq*/), tmp8/*lut_frac*/) >> 3;
      tmp5/*pha_freq*/ = Dmulsw_shr(tmp5/*pha_freq*/, tmp6/*seq*/);
      tmp4/*pha_speed*/ = Dmulsw_shr(89, tmp5/*pha_freq*/);
      tmp5/*pha_tmp*/ = (tmp3_pha_phase);
      
      // ---- mod="pha" input "phasemod" seq 1/1
      
      // -- mod="0" dstVar=tmp6/*phasemod*/
      tmp6/*phasemod*/ = 0;
      tmp5/*pha_tmp*/ += (tmp6/*phasemod*/ << 3);
      tmp5/*pha_tmp*/ = tmp5/*pha_tmp*/ & 0x3FFF;
      out = tmp5/*pha_tmp*/ >> (14 - 11);
      tmp3_pha_phase += tmp4/*pha_speed*/;
      
      // -- mod="lut" dstVar=out
      tmp4/*lut_idx*/ = (out >> 3);
      tmp5/*lut_frac*/ = (out & 7);
      out = curve_0_fm_choir_1_cycle_export_1b_0_[tmp4/*lut_idx*/ & 255];
      tmp6/*lut_r*/ = curve_0_fm_choir_1_cycle_export_1b_0_[(tmp4/*lut_idx*/ + 1) & 255];
      out += mulsw((short)(tmp6/*lut_r*/ - out), tmp5/*lut_frac*/) >> 3;
      
      // -- mod="$v_env_rmp" dstVar=out
      tmp4/*seq*/ = out;
      tmp4/*seq*/ = var_v_env_rmp_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="lut" dstVar=tmp4/*seq*/
      tmp5/*lut_idx*/ = (tmp4/*seq*/ >> 3);
      tmp6/*lut_frac*/ = (tmp4/*seq*/ & 7);
      tmp4/*seq*/ = curve_2_fm_choir_1_cycle_export_1b_0_[tmp5/*lut_idx*/ & 255];
      tmp7/*lut_r*/ = curve_2_fm_choir_1_cycle_export_1b_0_[(tmp5/*lut_idx*/ + 1) & 255];
      tmp4/*seq*/ += mulsw((short)(tmp7/*lut_r*/ - tmp4/*seq*/), tmp6/*lut_frac*/) >> 3;
      out = Dmulsw_shr(out, tmp4/*seq*/);
      
      // -- mod="$P_O3_LEVEL" dstVar=out
      
      // -- mod="sto v_o3" dstVar=out
      var_v_o3_fm_choir_1_cycle_export_1b_0_ = out;
      
      // -- mod="pha" dstVar=out
      
      // ---- mod="pha" input "freq" seq 1/1
      
      // -- mod="$P_O2_RATIO" dstVar=tmp5/*pha_freq*/
      tmp5/*pha_freq*/ = 3072;
      
      // -- mod="$v_env_rmp" dstVar=tmp5/*pha_freq*/
      tmp6/*seq*/ = tmp5/*pha_freq*/;
      tmp6/*seq*/ = var_v_env_rmp_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="lut" dstVar=tmp6/*seq*/
      tmp7/*lut_idx*/ = (tmp6/*seq*/ >> 3);
      tmp8/*lut_frac*/ = (tmp6/*seq*/ & 7);
      tmp6/*seq*/ = curve_4_fm_choir_1_cycle_export_1b_0_[tmp7/*lut_idx*/ & 255];
      tmp9/*lut_r*/ = curve_4_fm_choir_1_cycle_export_1b_0_[(tmp7/*lut_idx*/ + 1) & 255];
      tmp6/*seq*/ += mulsw((short)(tmp9/*lut_r*/ - tmp6/*seq*/), tmp8/*lut_frac*/) >> 3;
      tmp5/*pha_freq*/ = Dmulsw_shr(tmp5/*pha_freq*/, tmp6/*seq*/);
      tmp4/*pha_speed*/ = Dmulsw_shr(89, tmp5/*pha_freq*/);
      tmp5/*pha_tmp*/ = (tmp10_pha_phase);
      
      // ---- mod="pha" input "phasemod" seq 1/1
      
      // -- mod="0" dstVar=tmp6/*phasemod*/
      tmp6/*phasemod*/ = 0;
      
      // -- mod="$v_o3" dstVar=tmp6/*phasemod*/
      tmp7/*seq*/ = tmp6/*phasemod*/;
      tmp7/*seq*/ = var_v_o3_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="$P_O3_TO_O2" dstVar=tmp7/*seq*/
      tmp7/*seq*/ = Dmulsw_shr(tmp7/*seq*/, 40);
      tmp6/*phasemod*/ += tmp7/*seq*/;
      tmp5/*pha_tmp*/ += (tmp6/*phasemod*/ << 3);
      tmp5/*pha_tmp*/ = tmp5/*pha_tmp*/ & 0x3FFF;
      out = tmp5/*pha_tmp*/ >> (14 - 11);
      tmp10_pha_phase += tmp4/*pha_speed*/;
      
      // -- mod="lut" dstVar=out
      tmp4/*lut_idx*/ = (out >> 3);
      tmp5/*lut_frac*/ = (out & 7);
      out = curve_3_fm_choir_1_cycle_export_1b_0_[tmp4/*lut_idx*/ & 255];
      tmp6/*lut_r*/ = curve_3_fm_choir_1_cycle_export_1b_0_[(tmp4/*lut_idx*/ + 1) & 255];
      out += mulsw((short)(tmp6/*lut_r*/ - out), tmp5/*lut_frac*/) >> 3;
      
      // -- mod="$v_env_rmp" dstVar=out
      tmp4/*seq*/ = out;
      tmp4/*seq*/ = var_v_env_rmp_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="lut" dstVar=tmp4/*seq*/
      tmp5/*lut_idx*/ = (tmp4/*seq*/ >> 3);
      tmp6/*lut_frac*/ = (tmp4/*seq*/ & 7);
      tmp4/*seq*/ = curve_5_fm_choir_1_cycle_export_1b_0_[tmp5/*lut_idx*/ & 255];
      tmp7/*lut_r*/ = curve_5_fm_choir_1_cycle_export_1b_0_[(tmp5/*lut_idx*/ + 1) & 255];
      tmp4/*seq*/ += mulsw((short)(tmp7/*lut_r*/ - tmp4/*seq*/), tmp6/*lut_frac*/) >> 3;
      out = Dmulsw_shr(out, tmp4/*seq*/);
      
      // -- mod="$P_O2_LEVEL" dstVar=out
      
      // -- mod="sto v_o2" dstVar=out
      var_v_o2_fm_choir_1_cycle_export_1b_0_ = out;
      
      // -- mod="pha" dstVar=out
      
      // ---- mod="pha" input "freq" seq 1/1
      
      // -- mod="$P_O1_RATIO" dstVar=tmp5/*pha_freq*/
      tmp5/*pha_freq*/ = 2048;
      
      // -- mod="$v_env_rmp" dstVar=tmp5/*pha_freq*/
      tmp6/*seq*/ = tmp5/*pha_freq*/;
      tmp6/*seq*/ = var_v_env_rmp_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="lut" dstVar=tmp6/*seq*/
      tmp7/*lut_idx*/ = (tmp6/*seq*/ >> 3);
      tmp8/*lut_frac*/ = (tmp6/*seq*/ & 7);
      tmp6/*seq*/ = curve_7_fm_choir_1_cycle_export_1b_0_[tmp7/*lut_idx*/ & 255];
      tmp9/*lut_r*/ = curve_7_fm_choir_1_cycle_export_1b_0_[(tmp7/*lut_idx*/ + 1) & 255];
      tmp6/*seq*/ += mulsw((short)(tmp9/*lut_r*/ - tmp6/*seq*/), tmp8/*lut_frac*/) >> 3;
      tmp5/*pha_freq*/ = Dmulsw_shr(tmp5/*pha_freq*/, tmp6/*seq*/);
      tmp4/*pha_speed*/ = Dmulsw_shr(89, tmp5/*pha_freq*/);
      tmp5/*pha_tmp*/ = (tmp11_pha_phase);
      
      // ---- mod="pha" input "phasemod" seq 1/1
      
      // -- mod="0" dstVar=tmp6/*phasemod*/
      tmp6/*phasemod*/ = 0;
      
      // -- mod="$v_o2" dstVar=tmp6/*phasemod*/
      tmp7/*seq*/ = tmp6/*phasemod*/;
      tmp7/*seq*/ = var_v_o2_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="$P_O2_TO_O1" dstVar=tmp7/*seq*/
      tmp7/*seq*/ = Dmulsw_shr(tmp7/*seq*/, 20);
      tmp6/*phasemod*/ += tmp7/*seq*/;
      
      // -- mod="$v_o3" dstVar=tmp6/*phasemod*/
      tmp7/*seq*/ = tmp6/*phasemod*/;
      tmp7/*seq*/ = var_v_o3_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="$P_O3_TO_O1" dstVar=tmp7/*seq*/
      tmp7/*seq*/ = Dmulsw_shr(tmp7/*seq*/, 20);
      tmp6/*phasemod*/ += tmp7/*seq*/;
      tmp5/*pha_tmp*/ += (tmp6/*phasemod*/ << 3);
      tmp5/*pha_tmp*/ = tmp5/*pha_tmp*/ & 0x3FFF;
      out = tmp5/*pha_tmp*/ >> (14 - 11);
      tmp11_pha_phase += tmp4/*pha_speed*/;
      
      // -- mod="lut" dstVar=out
      tmp4/*lut_idx*/ = (out >> 3);
      tmp5/*lut_frac*/ = (out & 7);
      out = curve_6_fm_choir_1_cycle_export_1b_0_[tmp4/*lut_idx*/ & 255];
      tmp6/*lut_r*/ = curve_6_fm_choir_1_cycle_export_1b_0_[(tmp4/*lut_idx*/ + 1) & 255];
      out += mulsw((short)(tmp6/*lut_r*/ - out), tmp5/*lut_frac*/) >> 3;
      
      // -- mod="$v_env_rmp" dstVar=out
      tmp4/*seq*/ = out;
      tmp4/*seq*/ = var_v_env_rmp_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="lut" dstVar=tmp4/*seq*/
      tmp5/*lut_idx*/ = (tmp4/*seq*/ >> 3);
      tmp6/*lut_frac*/ = (tmp4/*seq*/ & 7);
      tmp4/*seq*/ = curve_8_fm_choir_1_cycle_export_1b_0_[tmp5/*lut_idx*/ & 255];
      tmp7/*lut_r*/ = curve_8_fm_choir_1_cycle_export_1b_0_[(tmp5/*lut_idx*/ + 1) & 255];
      tmp4/*seq*/ += mulsw((short)(tmp7/*lut_r*/ - tmp4/*seq*/), tmp6/*lut_frac*/) >> 3;
      out = Dmulsw_shr(out, tmp4/*seq*/);
      
      // -- mod="$P_O1_LEVEL" dstVar=out
      
      // -- mod="sto v_o1" dstVar=out
      var_v_o1_fm_choir_1_cycle_export_1b_0_ = out;
      
      // -- mod="$v_o1" dstVar=out
      out = var_v_o1_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="$P_O1_TO_OUT" dstVar=out
      out = Dmulsw_shr(out, 1433);
      
      // -- mod="$v_o2" dstVar=out
      tmp4/*seq*/ = out;
      tmp4/*seq*/ = var_v_o2_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="$P_O2_TO_OUT" dstVar=tmp4/*seq*/
      tmp4/*seq*/ = Dmulsw_shr(tmp4/*seq*/, 225);
      out += tmp4/*seq*/;
      
      // -- mod="$v_o3" dstVar=out
      tmp4/*seq*/ = out;
      tmp4/*seq*/ = var_v_o3_fm_choir_1_cycle_export_1b_0_;
      
      // -- mod="$P_O3_TO_OUT" dstVar=tmp4/*seq*/
      tmp4/*seq*/ = Dmulsw_shr(tmp4/*seq*/, 655);
      out += tmp4/*seq*/;
      
      // -- mod="hbx" dstVar=out
      tmp12_hbx_last = tmp12_hbx_last + (mulsw(((short)(out - tmp12_hbx_last)), 2047) >> 15);
      out = out - tmp12_hbx_last;
      

      short outIdeal = out;
      out += err;
      short outErr = outIdeal - (((out >> 4) << 4));
      err += outErr;
      if(out > 2047) out = 2047; else if(out < -2048) out = -2048;
      _d[outIdx++] = (char)(out >> (11-7));
   } /* end loop frames */
} /* end calc() */


void tsr_calc_waveform_simple3(char *_wfAddrProc, const char *_wfAddrStatic) {
   // smp: "sine" sz=24000 (23.43k) bProc=1
   calc_sine_0_                                 (_wfAddrProc +      0);  // total= 24000 (23.43k)
   // smp: "cycle_bd sat b" sz=4000 (3.9k) bProc=1
   calc_cycle_bd_sat_b_0_bd                     (_wfAddrProc +  24000);  // total=  4000 (  3.9k)
   // smp: "fm choir 1 cycle export 1b" sz=24000 (23.43k) bProc=1
   calc_fm_choir_1_cycle_export_1b_0_           (_wfAddrProc +  28000);  // total= 24000 (23.43k)
   // procedural sample size: 52000 (50.78k)
   // static     sample size: 0 (0k)
   // total      sample size: 52000 (50.78k)
}
