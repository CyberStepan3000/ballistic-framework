cmake_minimum_required(VERSION 3.20)
set(work "${CMAKE_CURRENT_BINARY_DIR}/cli-menu-test")
file(MAKE_DIRECTORY "${work}")

function(dialog input)
  file(WRITE "${work}/input" "${input}")
  execute_process(COMMAND "${CLI}" WORKING_DIRECTORY "${work}"
    INPUT_FILE "${work}/input" OUTPUT_VARIABLE out ERROR_VARIABLE err
    RESULT_VARIABLE code TIMEOUT 8)
  if(NOT code STREQUAL "0")
    message(FATAL_ERROR "Menu exit ${code}\n${out}\n${err}")
  endif()
  foreach(pattern IN LISTS ARGN)
    if(NOT "${out}${err}" MATCHES "${pattern}")
      message(FATAL_ERROR "Missing ${pattern}\n${out}\n${err}")
    endif()
  endforeach()
endfunction()

dialog("" "[+]-+[+]\n[|] Ballistic Framework [^\n]+[|]\n[|] Numerical methods[^\n]+[|]\n[+]-+[+]"
       "1 Kepler equation" "4 Orbit motion")
dialog("--help\n0\n" "Kepler solves" "At the shell")
dialog("3\ntrue\ntime\ndeg\n540\n0.6\n\n6000\n10\nq\n"
       "Time at periapsis" "passage_time_s=9010")
dialog("2\n1000 0.98\na,e\nkm\n1000\n0,99\n\n\nq\n"
       "Choose the parameter names first" "a [(]km, positive[)]"
       "Enter for Earth: 3[.]986004418e[+]14" "Enter for Earth: 6378[.]137 km"
       "body=Earth" "a_m=1000000" "reference_radius_m=6378137")
dialog("2\n\n\n1000000\n0.2,5\n0,2,5\n0,25\n\n\nq\n"
       "a [(]m, positive[)]" "Enter a finite number" "Enter for Earth: 6378137 m" "e=0[.]25")
dialog("bad\n1\n:back\n5\n0\n" "Choose one of" "Kepler solves")
dialog("3\nmean\ntime\nrad\n9\n2\n1\nm\n3\neccentric\ntrue\ndeg\n180\n0\nq\n"
       "elapsed_s=4" "true_rad=3[.]14159")
dialog("2\nrp,ra\nkm\n7\n8\n100\n\nq\n" "rp_m=7000" "ra_m=8000" "body=Custom" "Enter to skip altitudes")

# Two calculations in one session. Retry a malformed number and decline
# overwriting an existing file, then save using a path containing spaces.
file(WRITE "${work}/keep.csv" "keep\n")
file(REMOVE "${work}/orbit result.csv")
dialog("4\nkm\nwrong\n0.004\n0\n17\ndeg\n90\n16\n\ns\ncsv\nkeep.csv\nn\ns\ncsv\norbit result.csv\nm\n5\n0\n"
       "Enter a finite number" "Semimajor axis a [(]km, positive[)]" "M0 [(]deg[)]"
       "Vr_m_s=0" "File exists" "Saved orbit result.csv" "Kepler solves")
file(READ "${work}/keep.csv" preserved)
file(READ "${work}/orbit result.csv" saved)
if(NOT preserved STREQUAL "keep\n" OR NOT saved STREQUAL "status,r_m,Vr_m_s,Vn_m_s,V_m_s\nsuccess,4,0,2,2\n")
  message(FATAL_ERROR "Incorrect saved data or declined overwrite.")
endif()

file(WRITE "${work}/existing.txt" "old")
file(WRITE "${work}/iterations.tsv" "old history")
dialog("1\ndeg\n0\n180\nnewton\n\n\ny\ns\ntxt\nexisting.txt\ny\nh\ntsv\niterations.tsv\ny\nq\n"
       "E_rad=3[.]14159" "Saved existing.txt" "Saved iterations.tsv")
file(READ "${work}/existing.txt" result)
file(READ "${work}/iterations.tsv" history)
if(NOT result MATCHES "^method=newton status=converged" OR result MATCHES "iteration E_rad" OR
   NOT history MATCHES "^iteration\tE_rad" OR history MATCHES "method=")
  message(FATAL_ERROR "Result and history must be separate.")
endif()

dialog("4\nm\n4\n0\n0\nrad\n\n16\nnewton\ns\ncsv\nmissing-dir/result.csv\n:back\nq\n"
       "Could not save" "V_m_s=2")
