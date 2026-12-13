import csv
import pathlib
import tempfile
import unittest
from aa_native_ci import HEADER, audit, expected


class NativeAuditTests(unittest.TestCase):
    def setUp(self):
        self.tmp = tempfile.TemporaryDirectory()
        self.path = pathlib.Path(self.tmp.name) / 'paired.csv'
        self.rows = [list(k) + ['exact', k[-1]] + ['1'] * 11
                     for k in sorted(expected('sylvan', '1', 'smoke'))]

    def tearDown(self):
        self.tmp.cleanup()

    def check(self, code=0):
        with self.path.open('w', newline='') as stream:
            writer = csv.writer(stream)
            writer.writerow(HEADER)
            writer.writerows(self.rows)
        return audit(self.path, 'sylvan', '1', 'smoke', code)

    def change(self, policy, status):
        for i, row in enumerate(self.rows):
            if row[4] == policy:
                self.rows[i] = row[:5] + [status] + (['diagnostic'] if status.endswith('_failure') else [])
                break

    def test_exact(self):
        self.assertEqual(self.check()['ci_status'], 'PASS')

    def test_comparator_execution(self):
        self.change('sylvan4', 'execution_failure')
        result = self.check(1)
        self.assertEqual(result['ci_status'], 'PASS_WITH_COMPARATOR_FAILURES')
        self.assertEqual(result['comparison_coverage'], 'INCOMPLETE')
        self.assertEqual(result['performance_qualification'], 'NOT_EVALUATED')

    def test_internal_execution(self):
        self.change('aa', 'execution_failure')
        self.assertEqual(self.check(1)['ci_status'], 'FAIL')

    def test_control_execution(self):
        self.change('p', 'execution_failure')
        self.assertEqual(self.check(1)['ci_status'], 'FAIL')

    def test_semantic(self):
        self.change('sylvan4', 'semantic_failure')
        self.assertEqual(self.check(1)['ci_status'], 'FAIL')

    def test_infrastructure(self):
        self.change('sylvan4', 'infrastructure_failure')
        self.assertEqual(self.check(1)['ci_status'], 'FAIL')

    def test_truncated(self):
        self.rows.pop()
        self.assertEqual(self.check()['ci_status'], 'FAIL')

    def test_duplicate(self):
        self.rows.append(self.rows[0])
        self.assertEqual(self.check()['ci_status'], 'FAIL')

    def test_unexplained_exit(self):
        self.assertEqual(self.check(1)['ci_status'], 'FAIL')
        self.assertEqual(self.check(-9)['ci_status'], 'FAIL')

    def test_inconsistent_exit(self):
        self.change('sylvan4', 'execution_failure')
        self.assertEqual(self.check(0)['ci_status'], 'FAIL')

    def test_resource_timeout(self):
        self.change('sylvan4', 'resource')
        self.change('sylvan1', 'timeout')
        result = self.check()
        self.assertEqual(result['ci_status'], 'PASS')
        self.assertEqual(result['comparison_coverage'], 'INCOMPLETE')

    def test_malformed_exact(self):
        self.rows[0][-1] = 'nan'
        self.assertEqual(self.check()['ci_status'], 'FAIL')


if __name__ == '__main__':
    unittest.main()
