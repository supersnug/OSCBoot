import sys
import unittest
from pathlib import Path
from unittest.mock import Mock

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / "scripts"))
import check_pull_request as checks


class ContributionChecksTest(unittest.TestCase):
    def test_template_requires_reporter_input(self):
        template = (ROOT / ".github/pull_request_template.md").read_text()
        lines = list(checks.description_lines(template))
        self.assertEqual(checks.agreement(lines)[0], "failure")
        self.assertEqual(list(checks.issue_numbers(lines)), [])
        checked = template.replace("- [ ]", "- [x]") + "\nRefs #17\n"
        lines = list(checks.description_lines(checked))
        self.assertEqual(checks.agreement(lines)[0], "success")
        self.assertEqual(list(checks.issue_numbers(lines)), [17])

    def test_only_real_local_issues_count(self):
        repo = Mock()
        repo.is_issue.side_effect = lambda n: n == 3
        body = "Refs bve/OpenOSC#3\n> Fixes #3\n```\nRefs #3\n```\nRefs #2"
        self.assertEqual(checks.linked_issue(repo, list(checks.description_lines(body)))[0], "failure")
        repo.is_issue.assert_called_once_with(2)
        self.assertEqual(checks.linked_issue(repo, ["Fixes supersnug/OSCBoot#3"])[0], "success")
