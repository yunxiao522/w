<?php
require_once 'auto.php';
class branch
{
    /**分支名称 */
    private string $name;
    /**自动化 */
    private auto $auto;

    public function __construct(string $branchName, string $channel, string $prefix = "")
    {
        $this->name = $channel . '/' . substr($branchName, strlen($prefix));
        /**注册自动化 */
        // $this->auto = new auto();
    }

    /**判定分支是否存在 */
    public function exists(): bool
    {
        $output = [];
        $returnCode = 0;

        // 执行命令
        exec("git -C '../../' show-ref --verify --quiet refs/heads/{$this->name}/", $output, $returnCode);

        // 检查退出码：0 表示成功（分支存在），非0 表示失败
        return $returnCode === 0;
    }
    /**创建分支 */
    public function create()
    {
        var_dump(1);
        var_dump(exec("git checkout -b {$this->name} 2>&1"));
        return exec("git checkout -b {$this->name} 2>&1");
    }
}
