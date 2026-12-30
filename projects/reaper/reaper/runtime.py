"""Tree-walk runtime for Reaper's first stable language slice."""

from __future__ import annotations

import hashlib
import json
import math
import os
import platform
import re
import shutil
import stat
import subprocess
import tempfile
from datetime import datetime, timezone
from dataclasses import dataclass
from typing import Any, Callable

from .errors import ExecutionLimitError, ReaperRuntimeError
from .governance import ConsentAuthority
from .lexer import Token
from .parser import Node, parse
from .impact import catalog as impact_catalog, find_profile as impact_profile, rank_profiles as impact_rank, search_profiles as impact_search
from . import arithmetic, metric_space, native as pytyliki_native
from .debugger import RuntimeDebugger
from .ffi import CAbiLibrary, NativeFunction, PytylikiBridge
from .memory import HeapLimitError, MemoryManager, RegionError
from .modules import ModuleError, ModuleLoader
from .resources import ResourceError, ResourceHandle, ResourceManager
from .token_catalog import token_catalog, token_info, token_is_reserved


HOST_API_VERSION = 1


@dataclass(slots=True)
class Binding:
    value: Any
    mutable: bool


class Environment:
    def __init__(self, parent: Environment | None = None) -> None:
        self.parent = parent
        self.values: dict[str, Binding] = {}
        self.exports: set[str] = set()

    def define(self, name: str, value: Any, mutable: bool = False) -> None:
        if name in self.values:
            raise ReaperRuntimeError(f"'{name}' is already defined in this scope")
        self.values[name] = Binding(value, mutable)

    def get(self, name: str) -> Any:
        if name in self.values:
            return self.values[name].value
        if self.parent is not None:
            return self.parent.get(name)
        raise ReaperRuntimeError(f"unknown name '{name}'")

    def change(self, name: str, value: Any) -> None:
        if name in self.values:
            binding = self.values[name]
            if not binding.mutable:
                raise ReaperRuntimeError(f"'{name}' was declared with 'make' and cannot be changed; use 'vary'")
            binding.value = value
            return
        if self.parent is not None:
            self.parent.change(name, value)
            return
        raise ReaperRuntimeError(f"unknown name '{name}'")


@dataclass(slots=True)
class UserFunction:
    name: str
    parameters: list[str]
    body: Node
    closure: Environment


@dataclass(slots=True)
class Builtin:
    name: str
    callback: Callable[..., Any]
    minimum: int
    maximum: int | None


@dataclass(slots=True)
class ProcessHandle:
    """Opaque process handle returned by Reaper's explicit Host API."""

    process: Any
    argv: tuple[str, ...]


class _ReturnSignal(Exception):
    def __init__(self, value: Any) -> None:
        self.value = value


class Interpreter:
    def __init__(
        self,
        output: Callable[[str], None] = print,
        max_steps: int = 1_000_000,
        max_call_depth: int = 256,
        max_collection_items: int = 100_000,
        max_text_length: int = 1_000_000,
        allow_native_ffi: bool = False,
        max_heap_bytes: int = 64 * 1024 * 1024,
        max_open_resources: int = 64,
        debugger: RuntimeDebugger | None = None,
        consent_authority: ConsentAuthority | None = None,
        allow_process_execution: bool = False,
        allow_destructive_filesystem: bool = False,
        program_arguments: list[str] | None = None,
    ) -> None:
        if (
            max_steps < 1
            or max_call_depth < 1
            or max_collection_items < 1
            or max_text_length < 1
        ):
            raise ValueError("execution limits must be positive")
        self.output = output
        self.max_steps = max_steps
        self.max_call_depth = max_call_depth
        self.max_collection_items = max_collection_items
        self.max_text_length = max_text_length
        self.steps = 0
        self.call_depth = 0
        self.filename = "<memory>"
        self.globals = Environment()
        self.allow_native_ffi = allow_native_ffi
        self.allow_process_execution = bool(allow_process_execution)
        self.allow_destructive_filesystem = bool(allow_destructive_filesystem)
        self.program_arguments = list(program_arguments or [])
        if len(self.program_arguments) > 256 or any(
            not isinstance(item, str) or "\x00" in item or len(item.encode("utf-8")) > 16_384
            for item in self.program_arguments
        ):
            raise ValueError("program arguments must be at most 256 bounded NUL-free strings")
        self.memory = MemoryManager(max_heap_bytes=max_heap_bytes)
        self.resources = ResourceManager(max_open=max_open_resources)
        self.module_loader = ModuleLoader(self)
        self.debugger = debugger
        self.consent_authority = consent_authority
        self.call_stack: list[str] = []
        self._active_vm: Any = None
        self._current_environment: Environment | None = None
        self._ffi_libraries: list[Any] = []
        self._install_builtins()

    def _memory_roots(self) -> list[Any]:
        roots: list[Any] = [self.globals, self.module_loader.cache]
        if self._current_environment is not None:
            roots.append(self._current_environment)
        return roots

    def run(self, source: str, filename: str = "<memory>", engine: str = "treewalk") -> Any:
        if engine not in {"treewalk", "vm"}:
            raise ValueError("engine must be 'treewalk' or 'vm'")
        self.filename = filename
        tree = parse(source, filename)
        root = self.module_loader.begin_root(filename)
        try:
            if engine == "vm":
                from .ir import lower
                from .vm import VirtualMachine, assemble
                program = assemble(lower(tree, filename))
                machine = VirtualMachine(self, program)
                self._active_vm = machine
                try:
                    return machine.run()
                finally:
                    self._active_vm = None
            return self._execute_block(tree, self.globals, create_scope=False)
        except _ReturnSignal as signal:
            raise ReaperRuntimeError(f"{filename}: yield can only be used inside a craft function") from signal
        finally:
            self.resources.close_all()
            for library in reversed(self._ffi_libraries):
                library.close()
            self._ffi_libraries.clear()
            self.module_loader.end_root(root)
            self._current_environment = None
            self.memory.collect(self._memory_roots())

    def _tick(self, token: Token) -> None:
        self.steps += 1
        if self.steps > self.max_steps:
            raise ExecutionLimitError(
                f"{self.filename}:{token.line}:{token.column}: execution stopped after "
                f"{self.max_steps} steps; increase --steps only for programs you trust"
            )

    def _check_collection_size(self, values: Any, token: Token) -> Any:
        try:
            size = len(values)
        except (OverflowError, TypeError) as error:
            raise self._error(token, "collection size cannot be represented") from error
        if size > self.max_collection_items:
            raise self._error(
                token,
                f"collection item limit ({self.max_collection_items}) exceeded",
            )
        return values

    def _execute_block(self, block: Node, environment: Environment, create_scope: bool = True) -> Any:
        scope = Environment(environment) if create_scope else environment
        result = None
        for statement in block.children or []:
            result = self._execute(statement, scope)
        return result

    def _execute(self, node: Node, environment: Environment) -> Any:
        self._current_environment = environment
        if self.debugger is not None:
            self.debugger.before_statement(node.token, environment, self.call_stack, self.filename)
        self._tick(node.token)
        children = node.children or []
        if node.kind == "import":
            specifier, alias = node.value
            exports = self.module_loader.load(specifier, self.filename)
            if alias:
                environment.define(alias, exports)
            else:
                for symbol, value in exports.items():
                    environment.define(symbol, value)
        elif node.kind == "export":
            if children:
                declaration = children[0]
                self._execute(declaration, environment)
                if declaration.kind == "declare":
                    name = declaration.value[0]
                else:
                    name = declaration.value[0]
            else:
                name = node.value
            if name not in environment.values:
                raise self._error(node.token, f"cannot export undefined local name '{name}'")
            environment.exports.add(name)
        elif node.kind == "declare":
            name, mutable = node.value
            environment.define(name, self._evaluate(children[0], environment), mutable)
        elif node.kind == "change":
            environment.change(node.value, self._evaluate(children[0], environment))
        elif node.kind == "emit":
            self.output(self._display(self._evaluate(children[0], environment)))
        elif node.kind == "yield":
            value = self._evaluate(children[0], environment) if children else None
            raise _ReturnSignal(value)
        elif node.kind == "function":
            name, parameters = node.value
            environment.define(name, UserFunction(name, parameters, children[0], environment))
        elif node.kind == "when":
            if self._truthy(self._evaluate(children[0], environment)):
                return self._execute_block(children[1], environment)
            if len(children) == 3:
                return self._execute_block(children[2], environment)
        elif node.kind == "each":
            values = self._evaluate(children[0], environment)
            if not isinstance(values, (list, tuple, str, range)):
                raise self._error(node.token, "'each' needs a list, text, or range")
            self._check_collection_size(values, node.token)
            result = None
            for value in values:
                self._tick(node.token)
                scope = Environment(environment)
                scope.define(node.value, value)
                result = self._execute_block(children[1], scope)
            return result
        elif node.kind == "while":
            result = None
            while self._truthy(self._evaluate(children[0], environment)):
                self._tick(node.token)
                result = self._execute_block(children[1], environment)
            return result
        elif node.kind == "expression":
            return self._evaluate(children[0], environment)
        elif node.kind == "block":
            return self._execute_block(node, environment)
        else:
            raise self._error(node.token, f"unknown statement kind '{node.kind}'")
        return None
    def _evaluate(self, node: Node, environment: Environment) -> Any:
        self._current_environment = environment
        self._tick(node.token)
        children = node.children or []
        if node.kind == "literal":
            return node.value
        if node.kind == "name":
            return environment.get(node.value)
        if node.kind == "list":
            if len(children) > self.max_collection_items:
                raise self._error(
                    node.token,
                    f"collection item limit ({self.max_collection_items}) exceeded",
                )
            return self.memory.track([self._evaluate(item, environment) for item in children])
        if node.kind == "index":
            collection = self._evaluate(children[0], environment)
            index = self._evaluate(children[1], environment)
            try:
                if isinstance(collection, dict):
                    return collection[index]
                if isinstance(index, bool) or not isinstance(index, int):
                    raise TypeError("sequence indexes must be whole numbers")
                return collection[index]
            except (IndexError, KeyError, TypeError) as error:
                raise self._error(node.token, f"cannot read this index: {error}") from error
        if node.kind == "unary":
            value = self._evaluate(children[0], environment)
            if node.value == "NOT":
                return not self._truthy(value)
            if node.value == "-" and self._is_number(value):
                return -value
            raise self._error(node.token, "unary '-' expects a number")
        if node.kind == "call":
            callee = self._evaluate(children[0], environment)
            arguments = [self._evaluate(arg, environment) for arg in children[1:]]
            return self._call(callee, arguments, node.token)
        if node.kind == "binary":
            operator = node.value
            left = self._evaluate(children[0], environment)
            if operator == "AND":
                return self._evaluate(children[1], environment) if self._truthy(left) else left
            if operator == "OR":
                return left if self._truthy(left) else self._evaluate(children[1], environment)
            if operator == "::":
                right = children[1]
                if right.kind == "call":
                    callee = self._evaluate(right.children[0], environment)
                    arguments = [self._evaluate(arg, environment) for arg in right.children[1:]]
                else:
                    callee, arguments = self._evaluate(right, environment), []
                return self._call(callee, [left, *arguments], node.token)
            right = self._evaluate(children[1], environment)
            return self._binary(operator, left, right, node.token)
        raise self._error(node.token, f"unknown expression kind '{node.kind}'")

    def _binary(self, operator: str, left: Any, right: Any, token: Token) -> Any:
        if operator == "==":
            return self._equal(left, right)
        if operator == "!=":
            return not self._equal(left, right)
        if operator == "++":
            if isinstance(left, str) and isinstance(right, str):
                if len(left) + len(right) > self.max_text_length:
                    raise self._error(
                        token,
                        f"text length limit ({self.max_text_length}) exceeded",
                    )
                return left + right
            raise self._error(token, "'++' joins text values; convert other values with text()")
        if operator in {"<", "<=", ">", ">="}:
            compatible = (
                self._is_number(left) and self._is_number(right)
            ) or (type(left) is str and type(right) is str)
            if not compatible:
                raise self._error(token, f"'{operator}' needs two numbers or two text values")
            return {
                "<": left < right, "<=": left <= right,
                ">": left > right, ">=": left >= right,
            }[operator]
        if operator in {"+", "-", "*", "/", "//", "%", "**"}:
            if not (self._is_number(left) and self._is_number(right)):
                raise self._error(token, f"'{operator}' needs two numbers")
            if operator in {"/", "//", "%"} and right == 0:
                raise self._error(token, "division by zero")
            try:
                result = {
                    "+": lambda: left + right,
                    "-": lambda: left - right,
                    "*": lambda: left * right,
                    "/": lambda: left / right,
                    "//": lambda: left // right,
                    "%": lambda: left % right,
                    "**": lambda: left ** right,
                }[operator]()
            except (ArithmeticError, ValueError, TypeError) as error:
                raise self._error(token, f"numeric operation failed: {error}") from error
            if not isinstance(result, (int, float)) or isinstance(result, bool):
                raise self._error(token, "numeric operations must produce real numbers")
            if isinstance(result, float) and not math.isfinite(result):
                raise self._error(token, "numeric result is not finite")
            return result
        raise self._error(token, f"unknown operator '{operator}'")

    def _call(self, callee: Any, arguments: list[Any], token: Token) -> Any:
        if isinstance(callee, Builtin):
            valid = len(arguments) >= callee.minimum and (
                callee.maximum is None or len(arguments) <= callee.maximum
            )
            if not valid:
                expected = (
                    str(callee.minimum) if callee.minimum == callee.maximum
                    else f"at least {callee.minimum}" if callee.maximum is None
                    else f"{callee.minimum}..{callee.maximum}"
                )
                raise self._error(token, f"{callee.name}() expects {expected} arguments, got {len(arguments)}")
            try:
                return self.memory.track(callee.callback(*arguments))
            except ReaperRuntimeError:
                raise
            except (TypeError, ValueError, OverflowError) as error:
                raise self._error(token, f"{callee.name}(): {error}") from error
        if isinstance(callee, NativeFunction):
            try:
                return self.memory.track(callee(*arguments))
            except (TypeError, ValueError, OSError, RuntimeError) as error:
                raise self._error(token, f"native call {callee.symbol} failed: {error}") from error
        if getattr(callee, "__reaper_bytecode__", False):
            if self._active_vm is None:
                raise self._error(token, "bytecode function called outside the virtual machine")
            return self.memory.track(self._active_vm.call_function(callee, arguments, token))
        if isinstance(callee, UserFunction):
            if len(arguments) != len(callee.parameters):
                raise self._error(
                    token, f"{callee.name}() expects {len(callee.parameters)} arguments, got {len(arguments)}"
                )
            if self.call_depth >= self.max_call_depth:
                raise self._error(token, f"call-depth limit ({self.max_call_depth}) exceeded")
            local = Environment(callee.closure)
            for name, value in zip(callee.parameters, arguments):
                local.define(name, value)
            self.call_depth += 1
            self.call_stack.append(callee.name)
            try:
                try:
                    return self.memory.track(self._execute_block(callee.body, local, create_scope=False))
                except _ReturnSignal as signal:
                    return self.memory.track(signal.value)
            finally:
                self.call_stack.pop()
                self.call_depth -= 1
        raise self._error(token, "this value cannot be called")

    def _install_builtins(self) -> None:
        def register(name: str, callback: Callable[..., Any], minimum: int, maximum: int | None = None) -> None:
            self.globals.define(name, Builtin(name, callback, minimum, maximum))

        def sequence(value: Any) -> Any:
            if not isinstance(value, (list, tuple, str, range)):
                raise TypeError("expected a list, text, or range")
            try:
                size = len(value)
            except OverflowError as error:
                raise ValueError("collection length exceeds interpreter limits") from error
            if size > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return value

        def push(values: Any, item: Any) -> list[Any]:
            values = sequence(values)
            if len(values) >= self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return [*values, item]

        def bounded_range(*arguments: int) -> range:
            return sequence(self._range(*arguments))

        def bounded_size(value: Any) -> int:
            if not isinstance(value, (str, list, tuple, dict, range)):
                raise TypeError("expected text, list, map, or range")
            try:
                size = len(value)
            except OverflowError as error:
                raise ValueError("collection length exceeds interpreter limits") from error
            if size > self.max_collection_items:
                raise ValueError(                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            return size

        def integer(value: Any, label: str) -> int:
            if isinstance(value, bool) or not isinstance(value, int):
                raise TypeError(f"{label} must be a whole number")
            return value

        def euclidean_divmod(dividend: Any, divisor: Any) -> list[int]:
            dividend = integer(dividend, "dividend")
            divisor = integer(divisor, "divisor")
            if divisor == 0:
                raise ValueError("division by zero")
            quotient, remainder = divmod(dividend, abs(divisor))
            if divisor < 0:
                quotient = -quotient
            return [quotient, remainder]

        def partition(values: Any, count: Any) -> list[Any]:
            values = sequence(values)
            count = integer(count, "partition count")
            if count < 1:
                raise ValueError("partition count must be positive")
            if count > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            total = len(values)
            base, extra = divmod(total, count)
            result: list[Any] = []
            offset = 0
            for index in range(count):
                width = base + (1 if index < extra else 0)
                piece = values[offset:offset + width]
                result.append(piece if isinstance(values, str) else list(piece))
                offset += width
            return result

        def distribute(total: Any, count: Any) -> list[int]:
            total = integer(total, "total")
            count = integer(count, "distribution count")
            if count < 1:
                raise ValueError("distribution count must be positive")
            if count > self.max_collection_items:
                raise ValueError(
                    f"collection item limit ({self.max_collection_items}) exceeded"
                )
            quotient, remainder = euclidean_divmod(total, count)
            return [
                quotient + (1 if index < remainder else 0)
                for index in range(count)
            ]

        def proportional_split(total: Any, weights: Any) -> list[int]:
            total = integer(total, "total")
            if total < 0:
                raise ValueError("proportional total cannot be negative")
            weights = sequence(weights)
            if isinstance(weights, str) or not weights:
                raise TypeError("weights must be a non-empty list of whole numbers")
            normalized = [integer(weight, "weight") for weight in weights]
            if any(weight < 0 for weight in normalized):
                raise ValueError("weights must be non-negative")
            weight_sum = sum(normalized)
            if weight_sum == 0:
                raise ValueError("at least one weight must be positive")
            products = [total * weight for weight in normalized]
            allocations = [product // weight_sum for product in products]
            remainders = [product % weight_sum for product in products]
            undistributed = total - sum(allocations)
            priority = sorted(
                range(len(normalized)),
                key=lambda index: (-remainders[index], index),
            )
            for index in priority[:undistributed]:
                allocations[index] += 1
            return allocations

        def callback(value: Any) -> None:
            if not isinstance(value, (UserFunction, Builtin, NativeFunction)) and not getattr(value, "__reaper_bytecode__", False):
                raise TypeError("expected a Reaper function")

        def iterate(seed: Any, steps: Any, function: Any) -> list[Any]:
            callback(function)
            if isinstance(steps, bool) or not isinstance(steps, int) or steps < 0:
                raise ValueError("iterate steps must be a non-negative whole number")
            if steps + 1 > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            token = Token("BUILTIN", "iterate", 1, 1)
            history = [seed]
            value = seed
            for _ in range(steps):
                self._tick(token)
                value = self._call(function, [value], token)
                history.append(value)
            return history

        register("divmod_euclidean", euclidean_divmod, 2, 2)
        register("euclidean_divmod", euclidean_divmod, 2, 2)
        register("quotient", lambda dividend, divisor: euclidean_divmod(dividend, divisor)[0], 2, 2)
        register("remainder", lambda dividend, divisor: euclidean_divmod(dividend, divisor)[1], 2, 2)
        register("is_divisible", lambda dividend, divisor: euclidean_divmod(dividend, divisor)[1] == 0, 2, 2)
        register("partition", partition, 2, 2)
        register("distribute", distribute, 2, 2)
        register("proportional_split", proportional_split, 2, 2)
        register("size", bounded_size, 1, 1)
        register("text", self._display, 1, 1)
        register("number", self._to_number, 1, 1)
        register("kind", self._kind, 1, 1)
        register("range", bounded_range, 1, 3)
        register("push", push, 2, 2)
        register("first", lambda values: _first(sequence(values)), 1, 1)
        register("rest", lambda values: sequence(values)[1:], 1, 1)
        register("sum", lambda values: _sum(sequence(values)), 1, 1)
        register("sorted", lambda values, *options: self._sorted(sequence(values), callback, *options), 1, 3)
        register("sort_by", lambda values, fn, *direction: self._sort_by(sequence(values), callback, fn, direction[0] if direction else "asc"), 2, 3)
        register("map", lambda values, fn: self._map(sequence(values), callback, fn), 2, 2)
        register("keep", lambda values, fn: self._keep(sequence(values), callback, fn), 2, 2)
        register("filter", lambda values, fn: self._keep(sequence(values), callback, fn), 2, 2)
        register("fold", lambda values, initial, fn: self._fold(sequence(values), initial, callback, fn), 3, 3)
        register("reduce", lambda values, initial, fn: self._fold(sequence(values), initial, callback, fn), 3, 3)
        register("chunk", lambda values, width: self._chunk(sequence(values), width), 2, 2)
        register("take", lambda values, count: self._take(sequence(values), count), 2, 2)
        register("drop", lambda values, count: self._drop(sequence(values), count), 2, 2)
        register("flatten", lambda values: self._flatten(sequence(values)), 1, 1)
        register("reverse", lambda values: values[::-1] if isinstance(values, str) else list(reversed(sequence(values))), 1, 1)
        register("unique", lambda values: self._unique(sequence(values)), 1, 1)
        register("split", self._split_text, 2, 2)
        register("join", self._join_text, 2, 2)
        register("trim", lambda value: self._require_text(value).strip(), 1, 1)
        register("lower", lambda value: self._require_text(value).lower(), 1, 1)
        register("upper", lambda value: self._require_text(value).upper(), 1, 1)
        register("replace", self._replace_text, 3, 4)
        register("contains", self._contains, 2, 2)
        register("starts_with", self._starts_with, 2, 2)
        register("ends_with", self._ends_with, 2, 2)
        register("say", lambda *values: self.output(" ".join(self._display(v) for v in values)), 1, None)
        register("ask", lambda prompt: input(self._display(prompt)), 1, 1)
        register("assert", self._assert, 1, 2)
        register("token_catalog", lambda *group: token_catalog(group[0] if group else None), 0, 1)
        register("token_info", token_info, 1, 1)
        register("token_is_reserved", token_is_reserved, 1, 1)

        def consent_check(token: Any, subject: Any, purpose: Any, scope: Any) -> bool:
            if self.consent_authority is None:
                raise ReaperRuntimeError(
                    "consent_check requires a host-injected ConsentAuthority"
                )
            if not all(isinstance(value, str) for value in (subject, purpose, scope)):
                raise TypeError("consent_check subject, purpose and scope must be text")
            return self.consent_authority.verify(
                token, subject=subject, purpose=purpose, scope=scope
            )

        def consent_revoke(token: Any) -> bool:
            if self.consent_authority is None:
                raise ReaperRuntimeError(
                    "consent_revoke requires a host-injected ConsentAuthority"
                )
            return self.consent_authority.revoke(token)

        register("consent_check", consent_check, 4, 4)
        register("consent_revoke", consent_revoke, 1, 1)

        def script_directory() -> Path:
            if self.filename.startswith("<") and self.filename.endswith(">"):
                return Path.cwd()
            return Path(self.filename).resolve().parent

        def open_file(path: Any, mode: Any = "r") -> ResourceHandle:
            if not isinstance(path, str) or not isinstance(mode, str):
                raise TypeError("file_open expects text path and mode")
            return self.resources.open_text(path, mode, script_directory())

        def with_file(path: Any, mode: Any, function: Any) -> Any:
            callback(function)
            handle = open_file(path, mode)
            try:
                return self._call(function, [handle], Token("BUILTIN", "with_file", 1, 1))
            finally:
                self.resources.close(handle)

        def ffi_open(path: Any) -> CAbiLibrary:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("ffi_open expects a native library path")
            library = CAbiLibrary(path)
            self._ffi_libraries.append(library)
            return library

        def ffi_bind(library: Any, symbol: Any, result_type: Any, argument_types: Any = "") -> NativeFunction:
            if not isinstance(library, CAbiLibrary):
                raise TypeError("ffi_bind expects a library returned by ffi_open")
            if not all(isinstance(value, str) for value in (symbol, result_type, argument_types)):
                raise TypeError("ffi_bind symbol and type signatures must be text")
            return library.bind(symbol, result_type, argument_types)

        def pytyliki_open(path: Any) -> PytylikiBridge:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("pytyliki_open expects a native library path")
            bridge = PytylikiBridge(path)
            self._ffi_libraries.append(bridge)
            return bridge

        def ffi_close(library: Any) -> None:
            if not isinstance(library, (CAbiLibrary, PytylikiBridge)):
                raise TypeError("ffi_close expects a handle returned by ffi_open or pytyliki_open")
            library.close()

        register("file_open", open_file, 1, 2)
        register("file_read", self.resources.read, 1, 1)
        register("file_write", self.resources.write, 2, 2)
        register("file_close", self.resources.close, 1, 1)
        register("with_file", with_file, 3, 3)
        register("resource_stats", self.resources.stats, 0, 0)
        register("heap_stats", self.memory.stats, 0, 0)
        register("heap_collect", lambda: self.memory.collect(self._memory_roots()), 0, 0)
        register("region_begin", self.memory.begin_region, 0, 0)
        register("region_end", lambda token: self.memory.end_region(token, self._memory_roots()), 1, 1)
        register("ffi_open", ffi_open, 1, 1)
        register("ffi_bind", ffi_bind, 3, 4)
        register("ffi_close", ffi_close, 1, 1)
        register("pytyliki_open", pytyliki_open, 1, 1)
        register(
            "pytyliki_bridge_norm",
            lambda values, bridge: self._require_pytyliki(bridge).norm(values),
            2, 2,
        )
        register(
            "pytyliki_bridge_dot",
            lambda left, right, bridge: self._require_pytyliki(bridge).dot(left, right),
            3, 3,
        )
        register(
            "pytyliki_bridge_distance",
            lambda left, right, bridge: self._require_pytyliki(bridge).distance(left, right),
            3, 3,
        )
        register(
            "pytyliki_bridge_orthogonal",
            lambda left, right, tolerance, bridge: self._require_pytyliki(bridge).orthogonal(
                left, right, tolerance
            ),
            4, 4,
        )

        def pytyliki_embedded_profiles(path: Any) -> list[dict[str, Any]]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(path, str):
                raise TypeError("pytyliki_embedded_profiles expects an explicit library path")
            return pytyliki_native.pytyliki_embedded_profiles(path)

        def pytyliki_embedded_budget(
            profile_id: Any, text_bytes: Any, rodata_bytes: Any, data_bytes: Any,
            bss_bytes: Any, noinit_bytes: Any, stack_reserve_bytes: Any, path: Any
        ) -> dict[str, Any]:
            if not self.allow_native_ffi:
                raise ValueError("native FFI is disabled; run with --allow-native-ffi")
            if not isinstance(profile_id, str) or not isinstance(path, str):
                raise TypeError("pytyliki_embedded_budget expects a profile id and an explicit library path")
            sections = {
                "text_bytes": text_bytes,
                "rodata_bytes": rodata_bytes,
                "data_bytes": data_bytes,
                "bss_bytes": bss_bytes,
                "noinit_bytes": noinit_bytes,
                "stack_reserve_bytes": stack_reserve_bytes,
            }
            return pytyliki_native.pytyliki_embedded_budget(profile_id, sections, path)

        register("pytyliki_embedded_profiles", pytyliki_embedded_profiles, 1, 1)
        register("pytyliki_embedded_budget", pytyliki_embedded_budget, 8, 8)

        register("impact_catalog", impact_catalog, 0, 0)
        register("impact_profile", impact_profile, 1, 1)
        register("impact_search", impact_search, 1, 1)
        register("impact_rank", lambda profiles, dimension: impact_rank(sequence(profiles), dimension), 2, 2)
        register("metric_dot", lambda left, right: metric_space.dot(sequence(left), sequence(right)), 2, 2)
        register("vector_norm", lambda values, *kind: metric_space.vector_norm(sequence(values), kind[0] if kind else "l2"), 1, 2)
        register("vector_normalize", lambda values: metric_space.normalize(sequence(values)), 1, 1)
        register("normalize_vector", lambda values: metric_space.normalize(sequence(values)), 1, 1)
        register("manhattan_distance", lambda left, right: metric_space.manhattan_distance(sequence(left), sequence(right)), 2, 2)
        register("chebyshev_distance", lambda left, right: metric_space.chebyshev_distance(sequence(left), sequence(right)), 2, 2)
        register("squared_euclidean_distance", lambda left, right: metric_space.squared_euclidean_distance(sequence(left), sequence(right)), 2, 2)
        register("cosine_similarity", lambda left, right: metric_space.cosine_similarity(sequence(left), sequence(right)), 2, 2)
        register("angle_between", lambda left, right: metric_space.angle_between(sequence(left), sequence(right)), 2, 2)
        register("vector_projection", lambda vector, onto: metric_space.project(vector, onto), 2, 2)
        register("vector_centroid", lambda vectors: metric_space.centroid(sequence(vectors)), 1, 1)
        register("euclidean_distance", lambda left, right: metric_space.euclidean_distance(sequence(left), sequence(right)), 2, 2)
        register("is_orthogonal", lambda left, right, *tol: metric_space.is_orthogonal(
            sequence(left), sequence(right), tol[0] if tol else 1e-12
        ), 2, 3)
        register("quadratic_form", lambda values, matrix: metric_space.quadratic_form(
            sequence(values), sequence(matrix)
        ), 2, 2)
        register("law_of_cosines", metric_space.law_of_cosines, 3, 3)
        register("de_gua_area", metric_space.de_gua_area, 3, 3)
        register("parseval_energy", lambda values: metric_space.parseval_energy(sequence(values)), 1, 1)
        register("unit_circle_residual", metric_space.unit_circle_residual, 1, 1)
        register("spherical_hypotenuse", metric_space.spherical_hypotenuse, 2, 2)
        register("hyperbolic_hypotenuse", metric_space.hyperbolic_hypotenuse, 2, 2)
        register("minkowski_interval", lambda ct, spatial: metric_space.minkowski_interval(
            ct, sequence(spatial)
        ), 2, 2)
        register("combine_variances", lambda values: metric_space.combine_uncorrelated_variances(
            sequence(values)
        ), 1, 1)
        register("reciprocal_altitude", metric_space.reciprocal_altitude, 2, 2)

        # Bounded arithmetic and sequence-composition primitives.
        register("multiply", arithmetic.multiply, 2, 2)
        register("product", lambda values: arithmetic.product(sequence(values)), 1, 1)
        register("compute", arithmetic.compute, 2, 3)
        register("calculate", arithmetic.compute, 2, 3)
        register("scale_values", lambda values, factor: arithmetic.scale(sequence(values), factor), 2, 2)
        register("amplify", arithmetic.amplify, 2, 2)
        register("compound", lambda left, right: arithmetic.compound(sequence(left), sequence(right)), 2, 2)
        register("expand", lambda values, count: arithmetic.expand(sequence(values), count), 2, 2)
        register("accumulate", lambda values: arithmetic.accumulate(sequence(values)), 1, 1)
        register("iterate", iterate, 3, 3)
        register("cross_multiply", lambda left, right: arithmetic.cross_multiply(sequence(left), sequence(right)), 2, 2)
        register("exponentiate", arithmetic.exponentiate, 2, 2)
        register("factorize", arithmetic.factor, 1, 1)
        register("combine", lambda left, right: arithmetic.combine(sequence(left), sequence(right)), 2, 2)
        register("fuse", lambda left, right: arithmetic.fuse(sequence(left), sequence(right)), 2, 2)
        register("aggregate", lambda values: arithmetic.aggregate(sequence(values)), 1, 1)
        register("pair", arithmetic.pair, 2, 2)
        register("couple", lambda left, right: arithmetic.couple(sequence(left), sequence(right)), 2, 2)
        register("convolve", lambda signal, kernel: arithmetic.convolve(sequence(signal), sequence(kernel)), 2, 2)
        register("cartesianize", lambda left, right: arithmetic.cartesianize(sequence(left), sequence(right)), 2, 2)
        from .federation import read_json, write_json, oplage_metrics, compare_oplage_snapshots
        from .native import pytyliki_norm, pytyliki_dot, pytyliki_distance, pytyliki_orthogonal
        register("read_json", read_json, 1, 1)
        register("write_json", write_json, 2, 2)
        register("oplage_metrics", oplage_metrics, 1, 1)
        register("oplage_compare", compare_oplage_snapshots, 2, 3)
        register("pytyliki_norm", pytyliki_norm, 2, 2)
        register("pytyliki_dot", pytyliki_dot, 3, 3)
        register("pytyliki_distance", pytyliki_distance, 3, 3)
        register("pytyliki_orthogonal", pytyliki_orthogonal, 4, 4)

        # Reaper Host API v1. Host inspection is read-only. Process creation is
        # a separate opt-in capability and never uses a shell.
        def _json_pairs(pairs: list[tuple[str, Any]]) -> dict[str, Any]:
            result: dict[str, Any] = {}
            for key, value in pairs:
                if key in result:
                    raise ValueError(f"duplicate JSON key: {key}")
                result[key] = value
            return result

        def _reject_json_constant(value: str) -> None:
            raise ValueError(f"non-finite JSON constant is not permitted: {value}")

        def _validate_json_tree(value: Any) -> Any:
            pending = [value]
            visited = 0
            while pending:
                current = pending.pop()
                visited += 1
                if visited > self.max_collection_items * 8:
                    raise ValueError("JSON structure exceeds the bounded node limit")
                if isinstance(current, dict):
                    if len(current) > self.max_collection_items:
                        raise ValueError("JSON object exceeds the map item limit")
                    for key, item in current.items():
                        if not isinstance(key, str):
                            raise TypeError("JSON object keys must be text")
                        pending.append(item)
                elif isinstance(current, list):
                    if len(current) > self.max_collection_items:
                        raise ValueError("JSON array exceeds the collection item limit")
                    pending.extend(current)
                elif isinstance(current, float) and not math.isfinite(current):
                    raise ValueError("JSON numbers must be finite")
                elif current is not None and not isinstance(current, (str, int, float, bool)):
                    raise TypeError(f"value of type {type(current).__name__} is not JSON-compatible")
                if isinstance(current, str) and len(current) > self.max_text_length:
                    raise ValueError("JSON text value exceeds the Reaper text limit")
            return value

        def json_parse(source: Any) -> Any:
            source = self._require_text(source)
            if len(source.encode("utf-8")) > self.max_text_length:
                raise ValueError("JSON input exceeds the Reaper text limit")
            try:
                value = json.loads(
                    source,
                    object_pairs_hook=_json_pairs,
                    parse_constant=_reject_json_constant,
                )
            except (json.JSONDecodeError, UnicodeError, RecursionError) as error:
                raise ValueError(f"invalid JSON: {error}") from error
            return _validate_json_tree(value)

        def json_encode(value: Any) -> str:
            _validate_json_tree(value)
            try:
                encoded = json.dumps(
                    value, ensure_ascii=False, sort_keys=True,
                    separators=(",", ":"), allow_nan=False,
                )
            except (TypeError, ValueError, OverflowError, RecursionError) as error:
                raise ValueError(f"value cannot be encoded as JSON: {error}") from error
            if len(encoded.encode("utf-8")) > self.max_text_length:
                raise ValueError("JSON output exceeds the Reaper text limit")
            return encoded

        def map_new() -> dict[str, Any]:
            return {}

        def map_set(value: Any, key: Any, item: Any) -> dict[str, Any]:
            if not isinstance(value, dict):
                raise TypeError("map_set expects a Map as its first argument")
            if not isinstance(key, str) or not key:
                raise TypeError("map keys must be non-empty text")
            if key not in value and len(value) >= self.max_collection_items:
                raise ValueError("map item limit exceeded")
            result = dict(value)
            result[key] = item
            return result

        def map_get(value: Any, key: Any, fallback: Any = None) -> Any:
            if not isinstance(value, dict):
                raise TypeError("map_get expects a Map as its first argument")
            if not isinstance(key, str):
                raise TypeError("map keys must be text")
            return value.get(key, fallback)

        def map_has(value: Any, key: Any) -> bool:
            if not isinstance(value, dict):
                raise TypeError("map_has expects a Map as its first argument")
            if not isinstance(key, str):
                raise TypeError("map keys must be text")
            return key in value

        def map_keys(value: Any) -> list[str]:
            if not isinstance(value, dict):
                raise TypeError("map_keys expects a Map")
            return sorted(value.keys())

        def env_get(name: Any, fallback: Any = None) -> Any:
            name = self._require_text(name)
            if not name or "\x00" in name or "=" in name:
                raise ValueError("environment variable name is invalid")
            return os.environ.get(name, fallback)

        def path_info(value: Any) -> dict[str, Any]:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("path_info expects non-empty path text")
            path = Path(value).expanduser()
            try:
                link_metadata = path.lstat()
            except FileNotFoundError:
                return {
                    "path": str(path), "exists": False, "is_symlink": False,
                    "is_file": False, "is_dir": False, "size_bytes": None,
                    "modified_ns": None, "executable": False,
                }
            is_link = stat.S_ISLNK(link_metadata.st_mode)
            try:
                metadata = path.stat()
                exists = True
            except OSError:
                metadata = None
                exists = False
            return {
                "path": str(path),
                "exists": exists,
                "is_symlink": is_link,
                "is_file": bool(metadata and stat.S_ISREG(metadata.st_mode)),
                "is_dir": bool(metadata and stat.S_ISDIR(metadata.st_mode)),
                "size_bytes": metadata.st_size if metadata and stat.S_ISREG(metadata.st_mode) else None,
                "modified_ns": metadata.st_mtime_ns if metadata else None,
                "executable": bool(metadata and (metadata.st_mode & 0o111)) if os.name != "nt" else bool(metadata and stat.S_ISREG(metadata.st_mode)),
            }

        def _reject_symlink_path(path: Path) -> None:
            absolute = path.absolute()
            current = Path(absolute.anchor)
            for part in absolute.parts[1:]:
                current = current / part
                try:
                    metadata = current.lstat()
                except FileNotFoundError:
                    continue
                if stat.S_ISLNK(metadata.st_mode):
                    raise ValueError(f"managed path contains a symbolic link: {current}")

        def path_list(value: Any) -> list[str]:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("path_list expects non-empty path text")
            directory = Path(value).expanduser()
            _reject_symlink_path(directory)
            if not directory.is_dir():
                raise ValueError(f"path_list target is not a directory: {directory}")
            try:
                entries = sorted(item.name for item in directory.iterdir())
            except OSError as error:
                raise ValueError(f"cannot list directory: {error}") from error
            if len(entries) > self.max_collection_items:
                raise ValueError("directory entry limit exceeded")
            return entries

        def path_read(value: Any, maximum: Any = None) -> str:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("path_read expects non-empty path text")
            limit = self.max_text_length if maximum is None else maximum
            if isinstance(limit, bool) or not isinstance(limit, int) or not 1 <= limit <= self.max_text_length:
                raise ValueError("path_read maximum must be within the configured text limit")
            path = Path(value).expanduser()
            _reject_symlink_path(path)
            if not path.is_file() or path.stat().st_size > limit:
                raise ValueError(f"file is missing, not regular, or larger than {limit} bytes")
            try:
                with path.open("rb") as stream:
                    raw = stream.read(limit + 1)
                if len(raw) > limit:
                    raise ValueError(f"file exceeds the {limit}-byte read limit")
                return raw.decode("utf-8")
            except (OSError, UnicodeError) as error:
                raise ValueError(f"cannot read bounded UTF-8 file: {error}") from error

        def file_read_bytes(value: Any, offset: Any = 0, count: Any = 64) -> list[int]:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("file_read_bytes expects non-empty path text")
            if isinstance(offset, bool) or not isinstance(offset, int) or offset < 0:
                raise ValueError("byte offset must be a non-negative integer")
            if isinstance(count, bool) or not isinstance(count, int) or not 0 <= count <= 1_048_576:
                raise ValueError("byte count must be within 0..1048576")
            path = Path(value).expanduser()
            _reject_symlink_path(path)
            if not path.is_file():
                raise ValueError("byte input must be a regular file")
            try:
                with path.open("rb") as stream:
                    stream.seek(offset)
                    return list(stream.read(count))
            except OSError as error:
                raise ValueError(f"cannot read file bytes: {error}") from error

        def path_write_atomic(value: Any, contents: Any) -> str:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("path_write_atomic expects non-empty path text")
            contents = self._require_text(contents)
            encoded = contents.encode("utf-8")
            if len(encoded) > self.max_text_length:
                raise ValueError("atomic file output exceeds the configured text limit")
            destination = Path(value).expanduser()
            parent = destination.parent
            _reject_symlink_path(parent)
            parent.mkdir(parents=True, exist_ok=True)
            if destination.is_symlink() or destination.is_dir():
                raise ValueError("atomic file destination cannot be a symbolic link or directory")
            descriptor = -1
            temporary_name: str | None = None
            try:
                descriptor, temporary_name = tempfile.mkstemp(
                    prefix=f".{destination.name}.", suffix=".tmp", dir=str(parent)
                )
                if os.name != "nt":
                    os.fchmod(descriptor, 0o600)
                with os.fdopen(descriptor, "wb") as stream:
                    descriptor = -1
                    stream.write(encoded)
                    stream.flush()
                    os.fsync(stream.fileno())
                os.replace(temporary_name, destination)
                if os.name != "nt":
                    directory_fd = os.open(parent, os.O_RDONLY)
                    try:
                        os.fsync(directory_fd)
                    finally:
                        os.close(directory_fd)
            except OSError as error:
                if descriptor >= 0:
                    os.close(descriptor)
                if temporary_name:
                    Path(temporary_name).unlink(missing_ok=True)
                raise ValueError(f"atomic file write failed: {error}") from error
            return str(destination)

        def path_mkdir(value: Any) -> str:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("path_mkdir expects non-empty path text")
            directory = Path(value).expanduser()
            _reject_symlink_path(directory)
            directory.mkdir(parents=True, exist_ok=True, mode=0o700)
            if not directory.is_dir():
                raise ValueError("path_mkdir target is not a directory")
            return str(directory)

        def path_remove_tree(value: Any, allowed_root: Any) -> bool:
            if not self.allow_destructive_filesystem:
                raise ValueError("path_remove_tree is disabled; run Reaper with --allow-destructive-fs")
            if not all(isinstance(item, str) and item and "\x00" not in item for item in (value, allowed_root)):
                raise TypeError("path_remove_tree expects target and allowed root text")
            target = Path(value).expanduser()
            root = Path(allowed_root).expanduser()
            _reject_symlink_path(target)
            _reject_symlink_path(root)
            if target.is_symlink() or root.is_symlink() or not root.exists() or not target.exists():
                raise ValueError("path_remove_tree target/root must be existing non-symlink paths")
            resolved_root = root.resolve(strict=True)
            resolved_target = target.resolve(strict=True)
            if resolved_target == resolved_root:
                raise ValueError("path_remove_tree cannot remove the allowed root")
            try:
                resolved_target.relative_to(resolved_root)
            except ValueError as error:
                raise ValueError("path_remove_tree target escapes the allowed root") from error
            if not resolved_target.is_dir():
                raise ValueError("path_remove_tree target must be a directory")
            shutil.rmtree(resolved_target)
            return True

        def sha256_file(value: Any) -> str:
            if not isinstance(value, str) or not value or "\x00" in value:
                raise TypeError("sha256_file expects non-empty path text")
            path = Path(value).expanduser()
            _reject_symlink_path(path)
            if not path.is_file():
                raise ValueError("sha256_file target must be a regular file")
            digest = hashlib.sha256()
            try:
                with path.open("rb") as stream:
                    for chunk in iter(lambda: stream.read(1_048_576), b""):
                        digest.update(chunk)
            except OSError as error:
                raise ValueError(f"cannot hash file: {error}") from error
            return digest.hexdigest()

        def sha256_text(value: Any) -> str:
            return hashlib.sha256(self._require_text(value).encode("utf-8")).hexdigest()

        def find_program(value: Any) -> str | None:
            if not isinstance(value, str) or not value or "\x00" in value or "/" in value or "\\" in value:
                raise ValueError("find_program expects a bare executable name")
            path_value = os.environ.get("PATH", "")
            extensions = [""]
            if os.name == "nt":
                extensions = [item.lower() for item in os.environ.get("PATHEXT", ".COM;.EXE;.BAT;.CMD").split(";")]
                if Path(value).suffix:
                    extensions = [""]
            for folder in path_value.split(os.pathsep):
                if not folder:
                    continue
                directory = Path(folder).expanduser()
                for extension in extensions:
                    candidate = directory / (value + extension)
                    if candidate.is_file() and (os.name == "nt" or os.access(candidate, os.X_OK)):
                        return str(candidate.resolve())
            return None

        def host_info() -> dict[str, Any]:
            system = platform.system().casefold()
            aliases = {
                "amd64": "x86_64", "x86_64": "x86_64", "x64": "x86_64",
                "i386": "x86", "i486": "x86", "i586": "x86", "i686": "x86",
                "arm64": "aarch64", "aarch64": "aarch64", "armv7l": "armv7",
            }
            machine = platform.machine().casefold()
            architecture = aliases.get(machine, machine.replace("-", "_"))
            host_os = "windows" if system == "windows" else "macos" if system == "darwin" else system
            memory_total = None
            cpu_features: list[str] = []
            gpu_devices: list[dict[str, str]] = []
            render_nodes: list[str] = []
            vulkan_found = False
            if system == "linux":
                try:
                    with Path("/proc/meminfo").open("r", encoding="ascii") as stream:
                        for line in stream:
                            if line.startswith("MemTotal:"):
                                parts = line.split()
                                if len(parts) > 1 and parts[1].isdigit():
                                    memory_total = int(parts[1]) * 1024
                                break
                except OSError:
                    pass
                try:
                    with Path("/proc/cpuinfo").open("r", encoding="utf-8", errors="replace") as stream:
                        content = stream.read(2 * 1024 * 1024)
                    for line in content.splitlines():
                        key, separator, values = line.partition(":")
                        if separator and key.strip().casefold() in {"flags", "features"}:
                            cpu_features = sorted(set(values.split()))
                            break
                except OSError:
                    pass
                drm = Path("/sys/class/drm")
                try:
                    for entry in sorted(drm.iterdir(), key=lambda item: item.name)[:96]:
                        if re.fullmatch(r"card[0-9]+", entry.name):
                            identity: dict[str, str] = {"drm_node": entry.name}
                            for field in ("vendor", "device"):
                                try:
                                    raw = (entry / "device" / field).read_text(encoding="ascii").strip().lower()
                                except OSError:
                                    continue
                                if re.fullmatch(r"0x[0-9a-f]{4}", raw):
                                    identity[field] = raw
                            if len(identity) > 1:
                                gpu_devices.append(identity)
                        elif re.fullmatch(r"renderD[0-9]+", entry.name):
                            render_nodes.append(entry.name)
                except OSError:
                    pass
                library_roots = [Path("/lib"), Path("/lib64"), Path("/usr/lib"), Path("/usr/lib64"), Path("/usr/local/lib")]
                candidates = list(library_roots)
                for root in library_roots:
                    try:
                        candidates.extend(item for item in root.iterdir() if item.is_dir())
                    except OSError:
                        pass
                for folder in candidates[:1024]:
                    try:
                        if any(item.is_file() for item in folder.glob("libvulkan.so*")):
                            vulkan_found = True
                            break
                    except OSError:
                        continue
            return {
                "schema": "reaper.host-capabilities.v1",
                "host_os": host_os,
                "host_architecture": architecture,
                "logical_cpu_count": os.cpu_count(),
                "memory_total_bytes": memory_total,
                "cpu_features": cpu_features,
                "gpu_devices": gpu_devices,
                "drm_render_nodes": sorted(render_nodes),
                "vulkan_loader_found": vulkan_found,
                "network_access_performed": False,
                "commands_executed": False,
                "system_settings_changed": False,
            }

        def spawn_process(argv: Any, cwd: Any = None, environment: Any = None) -> dict[str, Any]:
            if not self.allow_process_execution:
                raise ValueError("process_spawn is disabled; run Reaper with --allow-process")
            if not isinstance(argv, list) or not 1 <= len(argv) <= 128:
                raise TypeError("process argv must be a list containing 1..128 strings")
            if any(not isinstance(item, str) or "\x00" in item for item in argv):
                raise TypeError("process argv entries must be NUL-free text")
            if sum(len(item.encode("utf-8")) for item in argv) > 65_536:
                raise ValueError("process argv exceeds 64 KiB")
            working_directory = None
            if cwd is not None:
                if not isinstance(cwd, str) or "\x00" in cwd:
                    raise TypeError("process cwd must be path text or nothing")
                path = Path(cwd).expanduser()
                if not path.is_dir():
                    raise ValueError("process cwd must be an existing directory")
                working_directory = str(path.resolve())
            child_environment = dict(os.environ)
            if environment is not None:
                if not isinstance(environment, dict) or len(environment) > 128:
                    raise TypeError("process environment must be a Map with at most 128 entries")
                for key, item in environment.items():
                    if not isinstance(key, str) or not key or "=" in key or "\x00" in key:
                        raise ValueError("process environment contains an invalid variable name")
                    if not isinstance(item, str) or "\x00" in item:
                        raise ValueError(f"process environment {key} must be NUL-free text")
                    child_environment[key] = item
            options: dict[str, Any] = {
                "cwd": working_directory,
                "env": child_environment,
                "shell": False,
                "close_fds": True,
            }
            if os.name == "nt":
                options["creationflags"] = getattr(subprocess, "CREATE_NEW_PROCESS_GROUP", 0)
            else:
                options["start_new_session"] = True
            try:
                process = subprocess.Popen(list(argv), **options)
            except OSError as error:
                raise ValueError(f"cannot start process: {error}") from error
            handle = ProcessHandle(process, tuple(argv))
            return {"pid": int(process.pid), "handle": handle, "argv": list(argv), "state": "running"}

        def _check_process(value: Any) -> ProcessHandle:
            if not isinstance(value, ProcessHandle):
                raise TypeError("expected a ProcessHandle returned by process_spawn")
            return value

        def process_poll(value: Any) -> dict[str, Any]:
            handle = _check_process(value)
            code = handle.process.poll()
            return {
                "pid": int(handle.process.pid),
                "state": "running" if code is None else "exited",
                "exit_code": code,
            }

        def process_wait(value: Any, timeout_ms: Any = 0) -> dict[str, Any]:
            handle = _check_process(value)
            if isinstance(timeout_ms, bool) or not isinstance(timeout_ms, int) or not 0 <= timeout_ms <= 86_400_000:
                raise ValueError("process_wait timeout must be within 0..86400000 milliseconds")
            if timeout_ms == 0:
                code = handle.process.poll()
            else:
                try:
                    code = handle.process.wait(timeout=timeout_ms / 1000.0)
                except subprocess.TimeoutExpired:
                    code = None
            return {
                "pid": int(handle.process.pid),
                "state": "running" if code is None else "exited",
                "exit_code": code,
            }

        def utc_now() -> str:
            return datetime.now(timezone.utc).isoformat().replace("+00:00", "Z")

        register("program_args", lambda: list(self.program_arguments), 0, 0)
        register("json_parse", json_parse, 1, 1)
        register("json_encode", json_encode, 1, 1)
        register("map_new", map_new, 0, 0)
        register("map_set", map_set, 3, 3)
        register("map_get", map_get, 2, 3)
        register("map_has", map_has, 2, 2)
        register("map_keys", map_keys, 1, 1)
        register("env_get", env_get, 1, 2)
        register("host_info", host_info, 0, 0)
        register("path_info", path_info, 1, 1)
        register("path_list", path_list, 1, 1)
        register("path_read", path_read, 1, 2)
        register("file_read_bytes", file_read_bytes, 1, 3)
        register("path_write_atomic", path_write_atomic, 2, 2)
        register("path_mkdir", path_mkdir, 1, 1)
        register("path_remove_tree", path_remove_tree, 2, 2)
        register("sha256_file", sha256_file, 1, 1)
        register("sha256_text", sha256_text, 1, 1)
        register("find_program", find_program, 1, 1)
        register("process_spawn", spawn_process, 1, 3)
        register("process_poll", process_poll, 1, 1)
        register("process_wait", process_wait, 1, 2)
        register("utc_now", utc_now, 0, 0)

    @staticmethod
    def _require_pytyliki(value: Any) -> PytylikiBridge:
        if not isinstance(value, PytylikiBridge):
            raise TypeError("expected a Pytyliki bridge returned by pytyliki_open")
        return value

    @staticmethod
    def _require_text(value: Any) -> str:
        if not isinstance(value, str):
            raise TypeError("expected text")
        return value

    def _sorted(self, values: Any, validator: Callable[[Any], None], *options: Any) -> list[Any]:
        key_function = None
        direction = "asc"
        if len(options) == 1:
            if isinstance(options[0], str):
                direction = options[0]
            else:
                key_function = options[0]
        elif len(options) == 2:
            key_function, direction = options
        if direction not in ("asc", "desc"):
            raise ValueError("sort direction must be 'asc' or 'desc'")
        if key_function is not None:
            validator(key_function)
            key = lambda item: self._call(key_function, [item], Token("BUILTIN", "sorted", 1, 1))
        else:
            key = None
        return sorted(values, key=key, reverse=direction == "desc")

    def _sort_by(self, values: Any, validator: Callable[[Any], None], function: Any, direction: Any) -> list[Any]:
        return self._sorted(values, validator, function, direction)

    def _chunk(self, values: Any, width: Any) -> list[Any]:
        if isinstance(width, bool) or not isinstance(width, int) or width < 1:
            raise ValueError("chunk width must be a positive whole number")
        result = [values[index:index + width] for index in range(0, len(values), width)]
        if len(result) > self.max_collection_items:
            raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
        return result

    @staticmethod
    def _slice_count(count: Any, name: str) -> int:
        if isinstance(count, bool) or not isinstance(count, int) or count < 0:
            raise ValueError(f"{name} count must be a non-negative whole number")
        return count

    def _take(self, values: Any, count: Any) -> Any:
        return values[:self._slice_count(count, "take")]

    def _drop(self, values: Any, count: Any) -> Any:
        return values[self._slice_count(count, "drop"):]

    def _flatten(self, values: Any) -> list[Any]:
        result: list[Any] = []
        for item in values:
            if not isinstance(item, (list, tuple)):
                raise TypeError("flatten() expects a list of lists")
            if len(result) + len(item) > self.max_collection_items:
                raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
            result.extend(item)
        return result

    def _unique(self, values: Any) -> list[Any]:
        result: list[Any] = []
        seen: set[Any] = set()
        for item in values:
            try:
                marker = (type(item), item)
                if marker in seen:
                    continue
                seen.add(marker)
            except TypeError:
                if any(self._equal(item, previous) for previous in result):
                    continue
            result.append(item)
        return result

    def _split_text(self, value: Any, separator: Any) -> list[str]:
        value = self._require_text(value)
        separator = self._require_text(separator)
        if not separator:
            raise ValueError("split separator cannot be empty")
        result = value.split(separator)
        if len(result) > self.max_collection_items:
            raise ValueError(f"collection item limit ({self.max_collection_items}) exceeded")
        return result

    def _join_text(self, values: Any, separator: Any) -> str:
        if not isinstance(values, (list, tuple)):
            raise TypeError("join() expects a list of text values")
        separator = self._require_text(separator)
        if any(not isinstance(item, str) for item in values):
            raise TypeError("join() expects a list of text values")
        result = separator.join(values)
        if len(result) > self.max_text_length:
            raise ValueError(f"text length limit ({self.max_text_length}) exceeded")
        return result

    def _replace_text(self, value: Any, old: Any, new: Any, *count: Any) -> str:
        value, old, new = (self._require_text(item) for item in (value, old, new))
        if count and (isinstance(count[0], bool) or not isinstance(count[0], int) or count[0] < 0):
            raise ValueError("replace count must be a non-negative whole number")
        result = value.replace(old, new, count[0] if count else -1)
        if len(result) > self.max_text_length:
            raise ValueError(f"text length limit ({self.max_text_length}) exceeded")
        return result

    def _contains(self, container: Any, needle: Any) -> bool:
        if isinstance(container, str):
            if not isinstance(needle, str):
                raise TypeError("text membership expects text")
            return needle in container
        if isinstance(container, (list, tuple, range)):
            return any(self._equal(item, needle) for item in container)
        raise TypeError("contains() expects text or a sequence")

    def _starts_with(self, value: Any, prefix: Any) -> bool:
        return self._require_text(value).startswith(self._require_text(prefix))

    def _ends_with(self, value: Any, suffix: Any) -> bool:
        return self._require_text(value).endswith(self._require_text(suffix))

    def _map(self, values: Any, validator: Callable[[Any], None], function: Any) -> list[Any]:
        validator(function)
        return [self._call(function, [item], Token("BUILTIN", "map", 1, 1)) for item in values]

    def _keep(self, values: Any, validator: Callable[[Any], None], function: Any) -> list[Any]:
        validator(function)
        return [
            item for item in values
            if self._truthy(self._call(function, [item], Token("BUILTIN", "keep", 1, 1)))
        ]

    def _fold(self, values: Any, initial: Any, validator: Callable[[Any], None], function: Any) -> Any:
        validator(function)
        result = initial
        for item in values:
            result = self._call(function, [result, item], Token("BUILTIN", "fold", 1, 1))
        return result

    @staticmethod
    def _range(*arguments: int) -> range:
        if any(isinstance(value, bool) or not isinstance(value, int) for value in arguments):
            raise TypeError("range() arguments must be whole numbers")
        if len(arguments) == 1:
            return range(arguments[0])
        if len(arguments) == 2:
            return range(arguments[0], arguments[1])
        if arguments[2] == 0:
            raise ValueError("range() step cannot be zero")
        return range(*arguments)

    @staticmethod
    def _to_number(value: Any) -> int | float:
        if isinstance(value, bool):
            raise TypeError("booleans are not numbers")
        if isinstance(value, (int, float)):
            return value
        if isinstance(value, str):
            parsed = float(value) if "." in value else int(value)
            if isinstance(parsed, float) and not math.isfinite(parsed):
                raise ValueError("number must be finite")
            return parsed
        raise TypeError("cannot convert this value to a number")

    @staticmethod
    def _kind(value: Any) -> str:
        if value is None:
            return "nothing"
        if isinstance(value, bool):
            return "boolean"
        if isinstance(value, (int, float)):
            return "number"
        if isinstance(value, str):
            return "text"
        if isinstance(value, list):
            return "list"
        if isinstance(value, dict):
            return "map"
        if isinstance(value, (UserFunction, Builtin, NativeFunction)) or getattr(value, "__reaper_bytecode__", False):
            return "craft"
        if isinstance(value, ResourceHandle):
            return "resource"
        if isinstance(value, ProcessHandle):
            return "process"
        return "unknown"

    def _assert(self, condition: Any, message: Any = "assertion failed") -> None:
        if not self._truthy(condition):
            raise ReaperRuntimeError(self._display(message))

    @staticmethod
    def _truthy(value: Any) -> bool:
        return bool(value)

    @staticmethod
    def _is_number(value: Any) -> bool:
        return isinstance(value, (int, float)) and not isinstance(value, bool)

    def _equal(self, left: Any, right: Any) -> bool:
        if type(left) is not type(right):
            return False
        if isinstance(left, list):
            return len(left) == len(right) and all(self._equal(a, b) for a, b in zip(left, right))
        if isinstance(left, dict):
            return left.keys() == right.keys() and all(self._equal(left[key], right[key]) for key in left)
        return left == right

    def _display(self, value: Any) -> str:
        if value is None:
            return "nothing"
        if value is True:
            return "true"
        if value is False:
            return "false"
        if isinstance(value, list):
            return "[" + ", ".join(self._display(item) for item in value) + "]"
        if isinstance(value, str):
            return value
        if isinstance(value, range):
            return f"range({value.start}, {value.stop}, {value.step})"
        return str(value)

    def _error(self, token: Token, message: str) -> ReaperRuntimeError:
        return ReaperRuntimeError(f"{self.filename}:{token.line}:{token.column}: {message}")


def _raise_type(message: str) -> Any:
    raise TypeError(message)


def _first(values: Any) -> Any:
    if not values:
        raise ValueError("first() cannot read an empty sequence")
    return values[0]


def _sum(values: Any) -> int | float:
    if any(isinstance(value, bool) or not isinstance(value, (int, float)) for value in values):
        raise TypeError("sum() expects only numbers")
    return sum(values)


def run(
    source: str,
    filename: str = "<memory>",
    output: Callable[[str], None] = print,
    max_steps: int = 1_000_000,
    max_collection_items: int = 100_000,
    max_text_length: int = 1_000_000,
) -> Any:
    return Interpreter(
        output=output,
        max_steps=max_steps,
        max_collection_items=max_collection_items,
        max_text_length=max_text_length,
    ).run(source, filename)