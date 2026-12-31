apps += Regression::App
app_headers += apps/regression/app.h

app_regression_test_src += $(addprefix apps/regression/,\
  formula.cpp \
  linear_model_helper.cpp \
  regression_context.cpp \
  store.cpp \
)

app_regression_test_src += $(addprefix apps/regression/model/,\
  cubic_model.cpp \
  exponential_model.cpp \
  linear_model.cpp \
  logarithmic_model.cpp \
  logistic_model.cpp \
  model.cpp \
  power_model.cpp \
  proportional_model.cpp \
  quadratic_model.cpp \
  quartic_model.cpp \
  trigonometric_model.cpp \
)

app_regression_src = $(addprefix apps/regression/,\
  app.cpp \
  banner_view.cpp \
  calculation_controller.cpp \
  column_title_cell.cpp \
  comparison_controller.cpp \
  even_odd_double_buffer_text_cell_with_separator.cpp \
  graph_controller.cpp \
  graph_options_controller.cpp \
  graph_view.cpp \
  go_to_parameter_controller.cpp \
  regression_controller.cpp \
  residual_controller.cpp \
  store_controller.cpp \
  store_parameter_controller.cpp \
)

# The 3D tab uses the surfaces of the Graph app
ifeq ($(PLATFORM),simulator)
ifneq ($(filter graph,$(EPSILON_APPS)),)
SFLAGS += -DREGRESSION_SURFACES=1
app_regression_test_src += apps/regression/space/space_store.cpp
app_regression_src += $(addprefix apps/regression/space/,\
  space_banner_view.cpp \
  space_column_controller.cpp \
  space_data_controller.cpp \
  space_graph_controller.cpp \
  space_model_controller.cpp \
  space_view.cpp \
)
tests_src += apps/regression/test/space.cpp
endif
endif

app_regression_src += $(app_regression_test_src)
apps_src += $(app_regression_src)

i18n_files += $(call i18n_with_universal_for,regression/base)

tests_src += $(addprefix apps/regression/test/,\
  formula.cpp \
  model.cpp\
)

$(eval $(call depends_on_image,apps/regression/app.cpp,apps/regression/regression_icon.png))
