build_lib_example(
  NAME fhss-tree-example
  SOURCE_FILES fhss-tree-example.cc
  LIBRARIES_TO_LINK
    ${libsubghz-fhss}
    ${libcore}
    ${libnetwork}
    ${libinternet}
    ${libspectrum}
    ${libmobility}
    ${libapplications}
)
