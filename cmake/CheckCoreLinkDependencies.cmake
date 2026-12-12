# Core library link-line guard (Phase 0 dependency law).
#
# qfr_ribbon is a base widget library: it may depend on Qt Widgets only. It
# must never link QThemeEngine or MultiProcessShell. QTE integration belongs
# to the examples, the MPS demos, or Volition (a future optional qfr_qte
# target would be a separate component, not a qfr_ribbon dependency).
#
# The check reads the actual target_link_libraries() arguments through the
# LINK_LIBRARIES / INTERFACE_LINK_LIBRARIES target properties, so comments in
# CMake sources can never satisfy or fool it (a commented-out link line is
# not an argument and is not seen here). Examples and tests are not core
# targets and are exempt by construction.
#
# Failure is a configure-time FATAL_ERROR: the build never reaches the linker
# with a violated dependency law.

function(qfr_assert_core_link_isolated target)
	if(NOT TARGET ${target})
		message(WARNING "qfr_assert_core_link_isolated: target '${target}' does not exist; check skipped")
		return()
	endif()
	set(_qfr_forbidden
		"QThemeEngine"
		"qte_engine"
		"MultiProcessShell"
		"mps_host"
		"mps_client"
		"mps_ipc"
		"mps::"
	)
	foreach(_prop LINK_LIBRARIES INTERFACE_LINK_LIBRARIES)
		get_target_property(_qfr_items ${target} ${_prop})
		if(NOT _qfr_items)
			continue()
		endif()
		foreach(_qfr_item IN LISTS _qfr_items)
			foreach(_qfr_bad IN LISTS _qfr_forbidden)
				if(_qfr_item MATCHES "${_qfr_bad}")
					message(FATAL_ERROR
						"Dependency law violation: core target '${target}' links '${_qfr_item}' (found in ${_prop}).\n"
						"qfr_ribbon must not link QThemeEngine or MultiProcessShell.\n"
						"Move the integration into examples/, MPS demos/, Volition, or a future\n"
						"optional qfr_qte component target instead."
					)
				endif()
			endforeach()
		endforeach()
	endforeach()
endfunction()
