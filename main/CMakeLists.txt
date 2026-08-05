idf_component_register(SRCS "main.cpp"
                            "drivers/ad8232/ad8232.cpp"
                            "drivers/max30205/max30205.cpp"
                       INCLUDE_DIRS "."
                                    "drivers"
                                    "drivers/ad8232"
                                    "drivers/max30205")
