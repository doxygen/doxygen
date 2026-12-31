!// objective: distinguish a Fortran function result from a recursive call
!// check: 197__fortran__function__result_8f90.xml
!// config: OPTIMIZE_FOR_FORTRAN = YES
!// config: EXTRACT_ALL = YES
!// config: REFERENCES_RELATION = YES
!// config: REFERENCED_BY_RELATION = YES

integer function answer()
  ANSWER = 41
  answer = answer + 1
  call countdown(2)
end function answer

recursive subroutine countdown(n)
  integer, intent(in) :: n
  if (n > 0) call countdown(n-1)
end subroutine countdown

recursive integer function factorial(n) result(product)
  integer, intent(in) :: n
  product = 1
  if (n > 1) product = n * factorial(n-1)
end function factorial
