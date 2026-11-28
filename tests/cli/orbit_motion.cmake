function(check_motion expected_code stdout_pattern stderr_pattern)
  execute_process(COMMAND "${CLI}" orbit-motion ${ARGN}
    RESULT_VARIABLE code OUTPUT_VARIABLE out ERROR_VARIABLE err)
  if(NOT code STREQUAL "${expected_code}" OR NOT out MATCHES "${stdout_pattern}"
     OR NOT err MATCHES "${stderr_pattern}")
    message(FATAL_ERROR "Arguments: ${ARGN}\nExit: ${code}\n${out}\n${err}")
  endif()
endfunction()

check_motion(0 "--M0-rad" "^$" --help)
check_motion(0 "^status=success[\r\n]+r_m=4[\r\n]+Vr_m_s=0[\r\n]+Vn_m_s=2[\r\n]+V_m_s=2[\r\n]+$" "^$"
  --a-m 4 --e 0 --elapsed-s 17 --M0-rad 0.2 --mu-m3-s2 16)
check_motion(0 "Vr_m_s=-1[.]" "^$" --a-m 10 --e 0.6 --elapsed-s -4.853981633974483 --mu-m3-s2 40)
check_motion(0 "status=success" "^$" --a-m 7000000 --e 0 --elapsed-s 0)
check_motion(2 "^$" "Specify" --a-m 4 --e 0)
check_motion(2 "^$" "Duplicate option" --a-m 4 --a-m 5)
check_motion(2 "^$" "Expected" --a-m 4 --e 1 --elapsed-s 0)
check_motion(1 "^$" "kepler_status=max_iterations" --a-m 10 --e 0.6 --elapsed-s 4
  --mu-m3-s2 40 --method fixed-point --max-iterations 1)
