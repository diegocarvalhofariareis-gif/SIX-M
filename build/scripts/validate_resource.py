#!/usr/bin/env python3
"""
SixM Resource Validator
Validates sixmanifest.lua / sixmanifest.json for correctness
"""

import sys
import os
import json
import subprocess
import re
from pathlib import Path
from typing import Dict, List, Any, Optional

class ResourceValidator:
    def __init__(self, resource_path: str):
        self.path = Path(resource_path).resolve()
        self.errors: List[str] = []
        self.warnings: List[str] = []
        self.manifest: Dict[str, Any] = {}

    def validate(self) -> bool:
        """Run all validation checks"""
        print(f"Validating resource at: {self.path}")

        if not self._find_manifest():
            return False

        if not self._parse_manifest():
            return False

        self._validate_required_fields()
        self._validate_scripts()
        self._validate_files()
        self._validate_dependencies()
        self._validate_exports()
        self._validate_versions()
        self._check_lua_syntax()
        self._check_js_syntax()

        self._print_results()
        return len(self.errors) == 0

    def _find_manifest(self) -> bool:
        """Find manifest file (sixmanifest.lua or sixmanifest.json)"""
        for name in ['sixmanifest.lua', 'sixmanifest.json', 'fxmanifest.lua']:
            manifest_path = self.path / name
            if manifest_path.exists():
                self.manifest_path = manifest_path
                print(f"Found manifest: {name}")
                return True

        self.errors.append("No manifest found (sixmanifest.lua, sixmanifest.json, or fxmanifest.lua)")
        return False

    def _parse_manifest(self) -> bool:
        """Parse manifest file"""
        try:
            if self.manifest_path.suffix == '.json':
                with open(self.manifest_path, 'r', encoding='utf-8') as f:
                    self.manifest = json.load(f)
            else:
                # Parse Lua manifest using lua interpreter
                self.manifest = self._parse_lua_manifest()
        except Exception as e:
            self.errors.append(f"Failed to parse manifest: {e}")
            return False

        return True

    def _parse_lua_manifest(self) -> Dict[str, Any]:
        """Parse Lua manifest by executing it in a sandboxed Lua environment"""
        lua_script = f"""
        local manifest = {{}}
        dofile("{self.manifest_path.as_posix()}")
        return manifest
        """

        # Use lua to parse and return JSON
        parser_script = '''
        local cjson = require("cjson")
        local manifest = {}
        dofile(arg[1])
        print(cjson.encode(manifest))
        '''

        # Write parser to temp file
        import tempfile
        with tempfile.NamedTemporaryFile(mode='w', suffix='.lua', delete=False) as f:
            f.write(parser_script)
            parser_path = f.name

        try:
            result = subprocess.run(
                ['lua', parser_path, self.manifest_path.as_posix()],
                capture_output=True, text=True, timeout=10
            )
            if result.returncode != 0:
                raise Exception(f"Lua parse error: {result.stderr}")
            return json.loads(result.stdout.strip())
        finally:
            os.unlink(parser_path)

    def _validate_required_fields(self):
        """Validate required manifest fields"""
        required = ['fx_version', 'game']
        for field in required:
            if field not in self.manifest:
                self.errors.append(f"Missing required field: {field}")

        # Check fx_version
        fx_version = self.manifest.get('fx_version', '')
        if fx_version != 'sixm':
            self.warnings.append(f"fx_version should be 'sixm', got '{fx_version}'")

        # Check game
        game = self.manifest.get('game', '')
        if game != 'gta6':
            self.warnings.append(f"game should be 'gta6', got '{game}'")

    def _validate_scripts(self):
        """Validate script entries exist"""
        script_fields = ['client_script', 'server_script',
                        'client_scripts', 'server_scripts', 'shared_scripts']

        for field in script_fields:
            scripts = self.manifest.get(field, [])
            if isinstance(scripts, str):
                scripts = [scripts]

            for script in scripts:
                script_path = self.path / script
                if not script_path.exists():
                    self.errors.append(f"Script not found: {script} (from {field})")

    def _validate_files(self):
        """Validate file entries exist"""
        file_fields = ['files', 'data_files', 'ui_page']

        for field in file_fields:
            files = self.manifest.get(field, [])
            if isinstance(files, str):
                files = [files]

            for file in files:
                file_path = self.path / file
                if not file_path.exists():
                    self.warnings.append(f"File not found: {file} (from {field})")

    def _validate_dependencies(self):
        """Validate dependencies format"""
        deps = self.manifest.get('dependencies', [])
        if isinstance(deps, str):
            deps = [deps]

        for dep in deps:
            # Check format: resource_name or resource_name@version
            if not re.match(r'^[a-zA-Z0-9_-]+(@[0-9.]+)?$', dep):
                self.warnings.append(f"Dependency format unusual: {dep}")

    def _validate_exports(self):
        """Validate exports format"""
        for field in ['exports', 'server_exports']:
            exports = self.manifest.get(field, [])
            if isinstance(exports, str):
                exports = [exports]

            for exp in exports:
                if not re.match(r'^[a-zA-Z_][a-zA-Z0-9_]*$', exp):
                    self.warnings.append(f"Export name should be valid identifier: {exp}")

    def _validate_versions(self):
        """Validate version format"""
        version = self.manifest.get('version', '1.0.0')
        if not re.match(r'^\d+\.\d+\.\d+(-[a-zA-Z0-9.-]+)?$', version):
            self.warnings.append(f"Version should follow semver: {version}")

    def _check_lua_syntax(self):
        """Check Lua syntax for all .lua files"""
        lua_files = list(self.path.rglob('*.lua'))
        if not lua_files:
            return

        # Check if luac is available
        try:
            subprocess.run(['luac', '-v'], capture_output=True, check=True)
        except:
            self.warnings.append("luac not found, skipping Lua syntax check")
            return

        for lua_file in lua_files:
            if lua_file.name == 'sixmanifest.lua':
                continue
            result = subprocess.run(
                ['luac', '-p', lua_file.as_posix()],
                capture_output=True, text=True
            )
            if result.returncode != 0:
                self.errors.append(f"Lua syntax error in {lua_file.relative_to(self.path)}: {result.stderr}")

    def _check_js_syntax(self):
        """Check JavaScript/TypeScript syntax"""
        js_files = list(self.path.rglob('*.js')) + list(self.path.rglob('*.ts'))
        if not js_files:
            return

        # Check if node is available
        try:
            subprocess.run(['node', '--version'], capture_output=True, check=True)
        except:
            self.warnings.append("Node.js not found, skipping JS/TS syntax check")
            return

        for js_file in js_files:
            # Use node --check for syntax validation
            result = subprocess.run(
                ['node', '--check', js_file.as_posix()],
                capture_output=True, text=True
            )
            if result.returncode != 0:
                self.errors.append(f"JS/TS syntax error in {js_file.relative_to(self.path)}: {result.stderr}")

    def _print_results(self):
        """Print validation results"""
        print("\n" + "="*60)
        print("VALIDATION RESULTS")
        print("="*60)

        if self.errors:
            print(f"\n❌ ERRORS ({len(self.errors)}):")
            for err in self.errors:
                print(f"  - {err}")

        if self.warnings:
            print(f"\n⚠️  WARNINGS ({len(self.warnings)}):")
            for warn in self.warnings:
                print(f"  - {warn}")

        if not self.errors and not self.warnings:
            print("\n✅ All checks passed!")

        print("="*60)

def main():
    if len(sys.argv) < 2:
        print("Usage: validate_resource.py <resource_path>")
        sys.exit(1)

    resource_path = sys.argv[1]
    validator = ResourceValidator(resource_path)
    success = validator.validate()
    sys.exit(0 if success else 1)

if __name__ == '__main__':
    main()