#pragma once

/**
 *@brief Marca parâmetros (ou o this implícito) cujo tempo de vida limita o do
 * valor retornado/objeto construído. Usa [[clang::lifetimebound]] somente
 * quando o compilador suporta o atributo; caso contrário fica vazio.
 */
#ifndef CPPAPI_LIFETIMEBOUND
#if defined(__has_cpp_attribute)
#if __has_cpp_attribute(clang::lifetimebound)
#define CPPAPI_LIFETIMEBOUND [[clang::lifetimebound]]
#endif
#endif
#endif

#ifndef CPPAPI_LIFETIMEBOUND
#define CPPAPI_LIFETIMEBOUND
#endif
