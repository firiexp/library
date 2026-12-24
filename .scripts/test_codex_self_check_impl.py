import tempfile
import unittest
from pathlib import Path
from unittest.mock import patch

import codex_self_check_impl as self_check
import sync_doc_titles_impl as sync_titles


class MarkdownLiquidTest(unittest.TestCase):
    def check_document(self, text: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "_md" / "geometry" / "sample.md"
            path.parent.mkdir(parents=True)
            path.write_text(text)
            with patch.object(self_check, "ROOT", root):
                return self_check.check_markdown_files()

    def test_initializer_in_code_fence(self):
        text = (
            "---\ntitle: example\n---\n\n```cpp\n"
            "vector<pair<long long, long long>> points = {{1, 2}, {3, 6}, {2, 1}};\n"
            "```\n"
        )
        problems = self.check_document(text)
        self.assertEqual(len(problems), 1)
        self.assertIn("_md/geometry/sample.md:6: unsafe Liquid opener '{{'", problems[0])
        self.assertIn("separate the characters with a space", problems[0])
        self.assertEqual(self.check_document(text.replace("{{1", "{ {1")), [])

    def test_liquid_openers_in_markdown(self):
        for literal in ("{{0}}", "{{ unterminated", "{% unknown %}", "{% unterminated"):
            for wrapper in ("{}", "`{}`", "${}$", "```cpp\n{}\n```", "~~~cpp\n{}\n~~~"):
                with self.subTest(literal=literal, wrapper=wrapper):
                    problems = self.check_document(wrapper.format(literal))
                    self.assertEqual(len(problems), 1)
                    self.assertIn("unsafe Liquid opener", problems[0])

    def test_line_numbers_after_code_fences(self):
        problems = self.check_document("```cpp\nint x = 0;\n```\n\n`{{0}}`\n{% bad %}\n")
        self.assertEqual(len(problems), 2)
        self.assertIn("sample.md:5:", problems[0])
        self.assertIn("sample.md:6:", problems[1])

    def test_raw_blocks(self):
        for start, end in (
            ("{% raw %}", "{% endraw %}"),
            ("{%- raw -%}", "{%- endraw -%}"),
        ):
            with self.subTest(start=start):
                text = start + "\n```cpp\nauto x = {{0}};\n{% unknown %}\n```\n" + end
                self.assertEqual(self.check_document(text + "\n" + text), [])
                problems = self.check_document(text + "\n{{0}}")
                self.assertEqual(len(problems), 1)
                self.assertIn("sample.md:7: unsafe Liquid opener", problems[0])

    def test_unbalanced_raw_blocks(self):
        for text, message in (
            ("\n{% raw %}\n{{0}}", "raw block is missing endraw"),
            ("\n{% endraw %}", "endraw without raw"),
            ("\n{% raw %}\n{% endraw", "raw block is missing endraw"),
        ):
            with self.subTest(text=text):
                problems = self.check_document(text)
                self.assertEqual(problems, [f"_md/geometry/sample.md:2: Liquid {message}"])

    def test_ordinary_braces_and_existing_complexity_rule(self):
        self.assertEqual(self.check_document("```cpp\nauto x = { {1, 2}, {3, 4}};\n```\n$O(N)$"), [])
        problems = self.check_document("`O(N)`")
        self.assertEqual(problems, ["_md/geometry/sample.md:1: complexity should use MathJax, not backticks"])

    def test_mathjax_validation(self):
        self.assertEqual(
            self.check_document(
                "半開区間 $[l, r)$ と $(a, b]$、集合 $\\{0, 1\\}$。\n\n$$\nf(x) = x^2\n$$\n"
            ),
            [],
        )
        self.assertIn(
            "_md/geometry/sample.md:1: unbalanced parentheses in MathJax expression",
            self.check_document("$O((N\\log N)$"),
        )
        self.assertIn(
            "_md/geometry/sample.md:1: unbalanced braces in MathJax expression",
            self.check_document("$O(N^{2)$"),
        )
        self.assertIn(
            "_md/geometry/sample.md:1: display math $$...$$ should span multiple lines",
            self.check_document("$$a + b = c$$"),
        )
        self.assertIn(
            "_md/geometry/sample.md:1: unbalanced '$' delimiter in MathJax",
            self.check_document("計算量は $O(N) である。"),
        )

    def test_guide_checks_and_links(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            cpp_path = root / "tree" / "path" / "hld.cpp"
            cpp_path.parent.mkdir(parents=True)
            cpp_path.write_text("int f() { return 0; }\n")
            md_path = root / "_md" / "tree" / "path" / "hld.md"
            md_path.parent.mkdir(parents=True)
            md_path.write_text("[guide](../../guides/sample_guide.html)\n")
            guide_path = root / ".competitive-verifier" / "docs" / "static" / "guides" / "sample_guide.md"
            guide_path.parent.mkdir(parents=True)
            guide_path.write_text("---\nlayout: page\ntitle: sample\n---\n\n[hld](../tree/path/hld.cpp.html)\n")
            with patch.object(self_check, "ROOT", root):
                self.assertEqual(self_check.check_markdown_files(), [])

            md_path.write_text("[bad](../guides/sample_guide.html)\n[missing](../../guides/none.html)\n")
            guide_path.write_text("[missing](../tree/path/nope.cpp.html)\n```cpp\nauto x = {{1}};\n```\n")
            with patch.object(self_check, "ROOT", root):
                problems = self_check.check_markdown_files()
            self.assertEqual(len(problems), 4)
            self.assertTrue(any("broken guide link '../guides/sample_guide.html'" in p for p in problems))
            self.assertTrue(any("broken guide link '../../guides/none.html'" in p for p in problems))
            self.assertTrue(any("broken library link '../tree/path/nope.cpp.html'" in p for p in problems))
            self.assertTrue(any("sample_guide.md:3: unsafe Liquid opener '{{'" in p for p in problems))


class LibraryFileCheckTest(unittest.TestCase):
    def check_library(self, text: str) -> list[str]:
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            path = root / "math" / "sample.cpp"
            path.parent.mkdir(parents=True)
            path.write_text(text)
            with patch.object(self_check, "ROOT", root):
                return self_check.check_library_files()

    def test_conditional_local_include_is_rejected(self):
        good = (
            "#ifndef SAMPLE_CPP\n"
            "#define SAMPLE_CPP\n"
            '#include "other.cpp"\n'
            "#endif\n"
        )
        self.assertEqual(self.check_library(good), [])

        bad = (
            "#ifndef SAMPLE_CPP\n"
            "#define SAMPLE_CPP\n"
            "#ifndef OTHER_DEFINED\n"
            '#include "other.cpp"\n'
            "#endif\n"
            "#endif\n"
        )
        problems = self.check_library(bad)
        self.assertEqual(len(problems), 1)
        self.assertIn("math/sample.cpp:4: conditional local include", problems[0])

        bad_unguarded = (
            "#ifdef ENABLE_OTHER\n"
            '#include "other.cpp"\n'
            "#endif\n"
        )
        problems = self.check_library(bad_unguarded)
        self.assertEqual(len(problems), 1)
        self.assertIn("math/sample.cpp:2: conditional local include", problems[0])


class SyncDocTitlesTest(unittest.TestCase):
    def test_missing_md_and_missing_title_entry_are_reported(self):
        with tempfile.TemporaryDirectory() as directory:
            root = Path(directory)
            (root / "math").mkdir(parents=True)
            (root / "_md" / "math").mkdir(parents=True)
            (root / "math" / "nodoc.cpp").write_text("int f() { return 0; }\n")
            (root / "math" / "notitle.cpp").write_text("int g() { return 0; }\n")
            (root / "_md" / "math" / "notitle.md").write_text(
                "---\ntitle: sample\ndocumentation_of: //math/notitle.cpp\n---\n"
            )
            with patch.object(sync_titles, "ROOT", root):
                doc_files = sync_titles.collect_doc_files()
                problems = sync_titles.collect_problems({}, doc_files)
            self.assertIn("library file without matching md: math/nodoc.cpp", problems)
            self.assertIn("md-backed file without title entry: math/notitle.cpp", problems)


if __name__ == "__main__":
    unittest.main()
