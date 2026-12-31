app_qr_test_src = $(addprefix apps/qr/,\
  data_table.cpp \
  latex.cpp \
  payload.cpp \
)

# The converter allocates memory and the buffers are large: not for calculators
ifeq ($(PLATFORM),simulator)

apps_src += $(app_qr_test_src)

ifeq ($(ION_QR_SCANNER),1)
apps_src += apps/qr/import_controller.cpp
endif

tests_src += $(addprefix apps/qr/test/,\
  data_table.cpp \
  latex.cpp \
  payload.cpp \
)

i18n_files += $(call i18n_without_universal_for,qr/base)

endif
