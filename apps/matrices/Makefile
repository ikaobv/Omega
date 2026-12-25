apps += Matrices::App
app_headers += apps/matrices/app.h

app_matrices_test_src = $(addprefix apps/matrices/,\
  matrix_store.cpp \
  solution.cpp \
  value.cpp \
  value_matrix.cpp \
)

app_matrices_src = $(addprefix apps/matrices/,\
  app.cpp \
  data_controller.cpp \
  operation_controller.cpp \
  size_controller.cpp \
  solution_cell.cpp \
  solution_controller.cpp \
  solution_text.cpp \
)

app_matrices_src += $(app_matrices_test_src)
apps_src += $(app_matrices_src)

i18n_files += $(call i18n_without_universal_for,matrices/base)

tests_src += $(addprefix apps/matrices/test/,\
  solution.cpp \
)

$(eval $(call depends_on_image,apps/matrices/app.cpp,apps/matrices/matrices_icon.png))
