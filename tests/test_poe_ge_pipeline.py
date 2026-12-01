import pathlib, subprocess, tempfile, unittest
class PoeGePipelineTests(unittest.TestCase):
 def test_vertex_index_transform_and_triangle_pipeline(self):
  root=pathlib.Path(__file__).resolve().parents[1];src=root/"3ds-test"/"source"
  with tempfile.TemporaryDirectory() as tmp:
   exe=pathlib.Path(tmp)/"poe-ge-pipeline-test"
   sources=["poe_ge_pipeline.c","poe_ge_state.c","poe_ge_address.c","poe_ge_vertex.c","poe_ge_float.c","poe_ge_primitive.c","poe_ge_transform.c","poe_psp_gum.c","poe_ge_matrix.c"]
   subprocess.run(["gcc","-std=c11","-Wall","-Wextra","-Werror","-I",str(src),str(root/"tests"/"poe_ge_pipeline_test.c"),*[str(src/x) for x in sources],"-lm","-o",str(exe)],check=True)
   subprocess.run([str(exe)],check=True)
if __name__=="__main__":unittest.main()
